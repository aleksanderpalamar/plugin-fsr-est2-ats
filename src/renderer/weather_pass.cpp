#include "renderer/weather_pass.hpp"
#include "renderer/fullscreen_draw.hpp"
#include "gpu/shader_compiler.hpp"

namespace neuralfx {
HRESULT WeatherPass::create_target(ID3D11Device* device, UINT width, UINT height, Target& target) {
    D3D11_TEXTURE2D_DESC description{};
    description.Width = width;
    description.Height = height;
    description.MipLevels = 1;
    description.ArraySize = 1;
    description.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    description.SampleDesc.Count = 1;
    description.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    std::array<float, 4 * grid_width * grid_height> zeros{};
    D3D11_SUBRESOURCE_DATA initial{zeros.data(), static_cast<UINT>(sizeof(float) * 4 * width), 0};
    HRESULT result = device->CreateTexture2D(&description, &initial, &target.texture);
    if (FAILED(result)) return result;
    result = device->CreateRenderTargetView(target.texture.Get(), nullptr, &target.output);
    if (FAILED(result)) return result;
    return device->CreateShaderResourceView(target.texture.Get(), nullptr, &target.input);
}

HRESULT WeatherPass::initialize(ID3D11Device* device, const std::filesystem::path& shader_directory) {
    reset();
    if (!device) return E_POINTER;
    auto file = shader_directory / L"weather.hlsl";
    HRESULT result = create_pixel_shader(device, file, "WeatherCellsMain", cells_shader_);
    if (SUCCEEDED(result)) result = create_pixel_shader(device, file, "WeatherStateMain", state_shader_);
    if (SUCCEEDED(result)) result = create_target(device, grid_width, grid_height, cells_);
    for (auto& state : states_)
        if (SUCCEEDED(result)) result = create_target(device, state_width, 1, state);
    if (FAILED(result)) reset();
    return result;
}

WeatherState WeatherPass::render(ID3D11DeviceContext* context, const WeatherInputs& inputs) noexcept {
    if (!context || !state_shader_ || !inputs.color || !inputs.depth) return {};
    draw_fullscreen(context, {inputs.vertex, cells_shader_.Get(), {inputs.color, inputs.depth, nullptr, nullptr},
        cells_.output.Get(), inputs.constants, nullptr, grid_width, grid_height});
    auto& previous = states_[1 - next_];
    auto& current = states_[next_];
    draw_fullscreen(context, {inputs.vertex, state_shader_.Get(),
        {inputs.color, inputs.depth, cells_.input.Get(), previous.input.Get()},
        current.output.Get(), inputs.constants, nullptr, state_width, 1});
    next_ = 1 - next_;
    return {current.input.Get(), current.texture.Get()};
}

void WeatherPass::reset() noexcept {
    states_ = {};
    cells_ = {};
    state_shader_.Reset();
    cells_shader_.Reset();
    next_ = 0;
}
}
