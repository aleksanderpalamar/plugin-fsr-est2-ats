#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"
#include "renderer/fullscreen_draw.hpp"
#include "renderer/photoreal_constants.hpp"
#include "screen_space_pass_fixture.hpp"

#include <algorithm>

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
Pixel graded(Fixture& fixture, ID3D11VertexShader* vertex, ID3D11PixelShader* pixel, Pixel color, float natural) {
    auto* device = fixture.gpu.device.Get();
    Config config;
    config.photoreal.natural_color = natural;
    auto parameters = make_photoreal_constants(config, false, false, false, 0, 0.0f);
    D3D11_BUFFER_DESC description{sizeof(parameters), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    D3D11_SUBRESOURCE_DATA data{&parameters, 0, 0};
    ComPtr<ID3D11Buffer> constants;
    require(SUCCEEDED(device->CreateBuffer(&description, &data, &constants)), "natural constants");
    std::vector<Pixel> pixels(width * height, color);
    auto input = create_input(device, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT,
        pixels.data(), static_cast<UINT>(width * sizeof(Pixel)));
    auto target = create_float_target(device, width, height);
    require(input && target, "natural resources");
    draw_fullscreen(fixture.gpu.context.Get(), {vertex, pixel, {input.Get(), nullptr, nullptr},
        target->view.Get(), constants.Get(), nullptr, width, height});
    auto output = read_pixels(fixture.gpu, target->texture.Get(), width, height);
    require(output.has_value(), "read natural output");
    return (*output)[height / 2 * width + width / 2];
}

float saturation(const Pixel& pixel) {
    float highest = std::max({pixel[0], pixel[1], pixel[2]});
    float lowest = std::min({pixel[0], pixel[1], pixel[2]});
    return highest > 0.0f ? (highest - lowest) / highest : 0.0f;
}
}

void natural_color_cases(Fixture& fixture) {
    auto directory = module_directory() / L"NeuralFX" / L"shaders";
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> pixel;
    require(SUCCEEDED(create_vertex_shader(fixture.gpu.device.Get(), directory / L"fullscreen.hlsl", "VSMain", vertex)),
        "vertex shader");
    require(SUCCEEDED(create_pixel_shader(fixture.gpu.device.Get(), directory / L"photoreal.hlsl", "PhotorealMain", pixel)),
        "photoreal shader");
    Pixel red{0.8f, 0.02f, 0.02f, 1.0f};
    auto vivid = graded(fixture, vertex.Get(), pixel.Get(), red, 0.0f);
    auto natural = graded(fixture, vertex.Get(), pixel.Get(), red, 1.0f);
    require_above(saturation(vivid), 0.71f, "vivid red exceeds the natural limit without natural color");
    require(saturation(natural) <= 0.705f, "strong red is tempered (saturation " + std::to_string(saturation(natural)) + ")");
    require(natural[0] > natural[1] && std::abs(natural[1] - natural[2]) < 0.01f, "hue is preserved");
    Pixel muted{0.20f, 0.24f, 0.18f, 1.0f};
    auto before = graded(fixture, vertex.Get(), pixel.Get(), muted, 0.0f);
    auto after = graded(fixture, vertex.Get(), pixel.Get(), muted, 1.0f);
    for (int channel = 0; channel < 3; ++channel)
        require_near(after[channel], before[channel], 1e-5f, "moderate colors are untouched");
}
