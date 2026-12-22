#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"
#include "renderer/appearance_pass.hpp"
#include "screen_space_pass_fixture.hpp"

#include <algorithm>
#include <cmath>
#include <string>

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
constexpr UINT scale = 2;

std::vector<float> enlarged(const std::vector<float>& depth) {
    std::vector<float> result(width * scale * height * scale);
    for (UINT y = 0; y < height * scale; ++y)
        for (UINT x = 0; x < width * scale; ++x)
            result[y * width * scale + x] = depth[(y / scale) * width + x / scale];
    return result;
}

std::vector<Pixel> appearance(Fixture& fixture, const SyntheticScene& scene, const std::vector<float>& depth,
    UINT depth_width, UINT depth_height) {
    auto* device = fixture.gpu.device.Get();
    auto file = module_directory() / L"NeuralFX" / L"shaders" / L"fullscreen.hlsl";
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> copy;
    require(SUCCEEDED(create_vertex_shader(device, file, "VSMain", vertex)), "vertex shader");
    require(SUCCEEDED(create_pixel_shader(device, file, "CopyMain", copy)), "copy shader");
    auto color = float_color(fixture, scene);
    auto view = create_input(device, depth_width, depth_height, DXGI_FORMAT_R32_FLOAT,
        depth.data(), static_cast<UINT>(depth_width * sizeof(float)));
    auto target = create_float_target(device, width, height);
    require(color && view && target, "scaled depth resources");
    AppearancePass pass;
    FullscreenDraw frame{vertex.Get(), nullptr, {color.Get(), view.Get(), nullptr, nullptr}, nullptr, nullptr,
        nullptr, width, height};
    auto* result = pass.render(device, fixture.gpu.context.Get(), frame, constants_for(settings_for(Projection{})));
    require(result != nullptr, "scaled depth appearance pass");
    draw_fullscreen(fixture.gpu.context.Get(), {vertex.Get(), copy.Get(), {result, nullptr, nullptr},
        target->view.Get(), nullptr, nullptr, width, height});
    auto output = read_pixels(fixture.gpu, target->texture.Get(), width, height);
    require(output.has_value(), "read scaled depth appearance");
    return *output;
}
}

void appearance_scaled_depth_cases(Fixture& fixture) {
    auto scene = make_scene(width, height, Projection{});
    for (size_t index = 0; index < scene.color.size(); ++index)
        if (scene.surfaces[index] != Surface::Sky) scene.color[index] = {0.4f, 0.4f, 0.4f, 1.0f};
    auto native = appearance(fixture, scene, scene.device_depth, width, height);
    auto scaled = appearance(fixture, scene, enlarged(scene.device_depth), width * scale, height * scale);
    float largest = 0.0f;
    float signal = 0.0f;
    for (size_t index = 0; index < native.size(); ++index)
        for (int channel = 0; channel < 3; ++channel) {
            largest = std::max(largest, std::abs(native[index][channel] - scaled[index][channel]));
            signal = std::max(signal, std::abs(native[index][channel]));
        }
    require_above(signal, 0.001f, "appearance responds to the scene");
    require(largest <= 1e-4f, "depth rendered at a larger scale matches screen-size depth (difference " +
        std::to_string(largest) + ")");
}
