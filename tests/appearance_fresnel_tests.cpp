#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"
#include "renderer/appearance_pass.hpp"
#include "screen_space_pass_fixture.hpp"

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
constexpr Band close_ground{Surface::Ground, 3.0f, 4.0f};
constexpr Band distant_ground{Surface::Ground, 9.0f, 11.0f};

std::vector<Pixel> residual(Fixture& fixture, const SyntheticScene& scene) {
    auto* device = fixture.gpu.device.Get();
    auto file = module_directory() / L"NeuralFX" / L"shaders" / L"fullscreen.hlsl";
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> copy;
    require(SUCCEEDED(create_vertex_shader(device, file, "VSMain", vertex)), "vertex shader");
    require(SUCCEEDED(create_pixel_shader(device, file, "CopyMain", copy)), "copy shader");
    auto color = float_color(fixture, scene);
    auto depth = create_input(device, width, height, DXGI_FORMAT_R32_FLOAT,
        scene.device_depth.data(), static_cast<UINT>(width * sizeof(float)));
    auto target = create_float_target(device, width, height);
    require(color && depth && target, "fresnel resources");
    AppearancePass pass;
    FullscreenDraw frame{vertex.Get(), nullptr, {color.Get(), depth.Get(), nullptr, nullptr}, nullptr, nullptr,
        nullptr, width, height};
    auto* result = pass.render(device, fixture.gpu.context.Get(), frame, constants_for(settings_for(Projection{})));
    require(result != nullptr, "fresnel appearance pass");
    draw_fullscreen(fixture.gpu.context.Get(), {vertex.Get(), copy.Get(), {result, nullptr, nullptr},
        target->view.Get(), nullptr, nullptr, width, height});
    auto output = read_pixels(fixture.gpu, target->texture.Get(), width, height);
    require(output.has_value(), "read fresnel residual");
    return *output;
}

float added(const SyntheticScene& scene, const std::vector<Pixel>& output, const Band& band) {
    return average(scene, band, [&](size_t index) { return output[index][1]; });
}
}

void appearance_fresnel_cases(Fixture& fixture) {
    auto scene = make_scene(width, height, Projection{});
    for (size_t index = 0; index < scene.color.size(); ++index)
        if (scene.surfaces[index] != Surface::Sky) scene.color[index] = {0.1f, 0.2f, 0.6f, 1.0f};
    auto output = residual(fixture, scene);
    float close = added(scene, output, close_ground);
    float distant = added(scene, output, distant_ground);
    require_above(close, 0.0f, "paint facing the camera still reflects");
    require_above(distant - close * 1.3f, 0.0f, "grazing paint reflects more (close " + std::to_string(close) +
        ", distant " + std::to_string(distant) + ")");
}
