#include "renderer/screen_space_pass.hpp"
#include "renderer/fullscreen_draw.hpp"
#include "gpu/shader_compiler.hpp"
#include "common/logger.hpp"

namespace neuralfx {
HRESULT ScreenSpacePass::initialize(ID3D11Device* device,
    const std::filesystem::path& shader_directory) {
    reset();
    if (!device) return E_POINTER;
    HRESULT result = create_vertex_shader(device, shader_directory / L"fullscreen.hlsl",
        "VSMain", vertex_);
    if (FAILED(result)) return result;
    result = create_pixel_shader(device, shader_directory / L"raytracing.hlsl", "TraceMain", pixel_);
    if (FAILED(result)) return result;
    D3D11_BUFFER_DESC description{};
    description.ByteWidth = sizeof(ScreenSpaceConstants);
    description.Usage = D3D11_USAGE_DEFAULT;
    description.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    result = device->CreateBuffer(&description, nullptr, &constants_);
    if (FAILED(result)) return result;
    if (FAILED(weather_.initialize(device, shader_directory)))
        log("Weather recognition unavailable; lighting uses neutral weather");
    if (FAILED(wet_.initialize(device, shader_directory)))
        log("Wet road reflection unavailable");
    return S_OK;
}

ID3D11ShaderResourceView* ScreenSpacePass::recognize_weather(ID3D11DeviceContext* context,
    const ScreenSpaceTargets& targets) noexcept {
    if (targets.weather) return targets.weather;
    auto state = weather_.render(context, {vertex_.Get(), targets.color, targets.depth, constants_.Get()});
    if (auto condition = readback_.observe(context, state.texture)) {
        try {
            if (auto line = weather_log_.observe(*condition)) log(*line);
        } catch (...) {
        }
    }
    return state.view;
}

void ScreenSpacePass::render(ID3D11DeviceContext* context, const ScreenSpaceTargets& targets,
    const ScreenSpaceConstants& constants) noexcept {
    if (!context || !pixel_ || !constants_) return;
    context->UpdateSubresource(constants_.Get(), 0, nullptr, &constants, 0, 0);
    auto* weather = recognize_weather(context, targets);
    auto* wet = wet_.render(context, {vertex_.Get(), targets.color, targets.depth, weather, constants_.Get(),
        targets.width, targets.height});
    draw_fullscreen(context, {vertex_.Get(), pixel_.Get(), {targets.color, targets.depth, weather, wet},
        targets.output, constants_.Get(), nullptr, targets.width, targets.height});
}

void ScreenSpacePass::reset() noexcept {
    wet_.reset();
    weather_.reset();
    readback_.reset();
    constants_.Reset();
    pixel_.Reset();
    vertex_.Reset();
}
}
