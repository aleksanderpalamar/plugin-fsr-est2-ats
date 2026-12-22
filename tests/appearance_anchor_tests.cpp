#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"
#include "renderer/appearance_pass.hpp"
#include "screen_space_pass_fixture.hpp"

#include <cmath>

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
constexpr int shift = 7;

float pattern(int x, int y) {
    return 0.32f + 0.12f * std::sin(x * 0.71f) * std::cos(y * 0.93f) + 0.05f * std::sin((x + 2 * y) * 1.37f);
}

std::vector<Pixel> scene(int offset) {
    std::vector<Pixel> pixels(width * height);
    for (UINT y = 0; y < height; ++y)
        for (UINT x = 0; x < width; ++x) {
            float value = pattern(static_cast<int>(x) - offset, static_cast<int>(y));
            pixels[y * width + x] = {value, value * 0.97f, value * 0.93f, 1.0f};
        }
    return pixels;
}

std::vector<Pixel> residual(Fixture& fixture, AppearancePass& pass, const std::vector<Pixel>& pixels) {
    auto* device = fixture.gpu.device.Get();
    auto* context = fixture.gpu.context.Get();
    auto file = module_directory() / L"NeuralFX" / L"shaders" / L"fullscreen.hlsl";
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> copy;
    require(SUCCEEDED(create_vertex_shader(device, file, "VSMain", vertex)), "vertex shader");
    require(SUCCEEDED(create_pixel_shader(device, file, "CopyMain", copy)), "copy shader");
    auto input = create_input(device, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT,
        pixels.data(), static_cast<UINT>(width * sizeof(Pixel)));
    auto target = create_float_target(device, width, height);
    require(input && target, "anchor resources");
    auto constants = constants_for(settings_for(Projection{}));
    pass.invalidate();
    FullscreenDraw frame{vertex.Get(), nullptr, {input.Get(), nullptr, nullptr, nullptr}, nullptr, nullptr,
        nullptr, width, height};
    auto* result = pass.render(device, context, frame, constants);
    require(result != nullptr, "anchor appearance pass");
    draw_fullscreen(context, {vertex.Get(), copy.Get(), {result, nullptr, nullptr}, target->view.Get(),
        nullptr, nullptr, width, height});
    auto output = read_pixels(fixture.gpu, target->texture.Get(), width, height);
    require(output.has_value(), "read anchor residual");
    return *output;
}
}

void appearance_anchor_cases(Fixture& fixture) {
    AppearancePass pass;
    auto still = residual(fixture, pass, scene(0));
    auto moved = residual(fixture, pass, scene(shift));
    float largest = 0.0f;
    float energy = 0.0f;
    for (UINT y = 2; y < height - 2; ++y)
        for (UINT x = 2; x + shift < width - 2; ++x) {
            const auto& before = still[y * width + x];
            const auto& after = moved[y * width + x + shift];
            for (int channel = 0; channel < 3; ++channel) {
                largest = std::max(largest, std::abs(before[channel] - after[channel]));
                energy = std::max(energy, std::abs(before[channel]));
            }
        }
    require_above(energy, 0.001f, "the pattern receives a correction");
    require(largest <= 1e-4f, "generated detail follows the image (largest difference " +
        std::to_string(largest) + ")");
}
