#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"
#include "renderer/fullscreen_draw.hpp"
#include "renderer/photoreal_constants.hpp"
#include "screen_space_pass_fixture.hpp"

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
struct Shaders {
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> photoreal;
};

Shaders compile_shaders(ID3D11Device* device) {
    auto directory = module_directory() / L"NeuralFX" / L"shaders";
    Shaders shaders;
    require(SUCCEEDED(create_vertex_shader(device, directory / L"fullscreen.hlsl", "VSMain", shaders.vertex)),
        "vertex shader");
    require(SUCCEEDED(create_pixel_shader(device, directory / L"photoreal.hlsl", "PhotorealMain", shaders.photoreal)),
        "photoreal shader");
    return shaders;
}

float encoded_output(Fixture& fixture, const Shaders& shaders, float value, float photographic) {
    auto* device = fixture.gpu.device.Get();
    Config config;
    config.photoreal.photographic_tone = photographic;
    auto parameters = make_photoreal_constants(config, false, false, false, 0, 0.0f);
    D3D11_BUFFER_DESC description{sizeof(parameters), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    D3D11_SUBRESOURCE_DATA data{&parameters, 0, 0};
    ComPtr<ID3D11Buffer> constants;
    require(SUCCEEDED(device->CreateBuffer(&description, &data, &constants)), "photoreal constants");
    std::vector<Pixel> pixels(width * height, {value, value, value, 1.0f});
    auto input = create_input(device, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT,
        pixels.data(), static_cast<UINT>(width * sizeof(Pixel)));
    auto target = create_float_target(device, width, height);
    require(input && target, "photoreal resources");
    draw_fullscreen(fixture.gpu.context.Get(), {shaders.vertex.Get(), shaders.photoreal.Get(),
        {input.Get(), nullptr, nullptr}, target->view.Get(), constants.Get(), nullptr, width, height});
    auto output = read_pixels(fixture.gpu, target->texture.Get(), width, height);
    require(output.has_value(), "read photoreal output");
    return (*output)[height / 2 * width + width / 2][1];
}
}

void photoreal_response_cases(Fixture& fixture) {
    auto shaders = compile_shaders(fixture.gpu.device.Get());
    require_near(encoded_output(fixture, shaders, 0.0f, 1.0f), 0.06f, 0.002f, "black becomes a photographic floor");
    require_near(encoded_output(fixture, shaders, 0.0f, 0.0f), 0.0f, 0.002f, "disabled response keeps black");
    float white = encoded_output(fixture, shaders, 1.0f, 1.0f);
    require(white <= 0.851f && white >= 0.80f, "white rolls off below 0.85 (measured " + std::to_string(white) + ")");
    require_above(encoded_output(fixture, shaders, 1.0f, 0.0f), 0.95f, "disabled response keeps white");
}
