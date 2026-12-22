#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"
#include "renderer/fullscreen_draw.hpp"
#include "renderer/photoreal_constants.hpp"
#include "screen_space_pass_fixture.hpp"

#include <cmath>
#include <fstream>

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
float texture_at(UINT x, UINT y) {
    float stone = 0.5f + 0.5f * std::sin(x * 1.91f + std::cos(y * 0.37f) * 3.0f) * std::cos(y * 1.53f);
    float leaf = 0.5f + 0.5f * std::sin((x + y) * 0.83f) * std::sin((x - y) * 0.29f);
    return 0.04f + 0.22f * (0.6f * stone + 0.4f * leaf);
}

float micro_contrast(const std::vector<Pixel>& pixels) {
    double total = 0.0;
    for (UINT y = 2; y < height - 2; ++y)
        for (UINT x = 2; x < width - 2; ++x) {
            auto value = [&](UINT px, UINT py) { return pixels[py * width + px][1]; };
            total += std::abs(4.0f * value(x, y) - value(x - 1, y) - value(x + 1, y) - value(x, y - 1) - value(x, y + 1));
        }
    return static_cast<float>(total / ((width - 4) * (height - 4)));
}

ComPtr<ID3D11Buffer> upload(ID3D11Device* device, const PhotorealConstants& parameters) {
    D3D11_BUFFER_DESC description{sizeof(parameters), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    D3D11_SUBRESOURCE_DATA data{&parameters, 0, 0};
    ComPtr<ID3D11Buffer> buffer;
    require(SUCCEEDED(device->CreateBuffer(&description, &data, &buffer)), "photoreal constants");
    return buffer;
}

std::vector<Pixel> run_chain(Fixture& fixture, const Config& config, const std::vector<Pixel>& source) {
    auto* device = fixture.gpu.device.Get();
    auto directory = module_directory() / L"NeuralFX" / L"shaders";
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> photoreal;
    ComPtr<ID3D11PixelShader> finish;
    require(SUCCEEDED(create_vertex_shader(device, directory / L"fullscreen.hlsl", "VSMain", vertex)), "vertex");
    require(SUCCEEDED(create_pixel_shader(device, directory / L"photoreal.hlsl", "PhotorealMain", photoreal)), "photoreal");
    require(SUCCEEDED(create_pixel_shader(device, directory / L"photoreal.hlsl", "FinishMain", finish)), "finish");
    auto constants = upload(device, make_photoreal_constants(config, true, false, false, 0, 0.0f));
    auto input = create_input(device, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT,
        source.data(), static_cast<UINT>(width * sizeof(Pixel)));
    auto stage = create_float_target(device, width, height);
    auto target = create_float_target(device, width, height);
    require(input && stage && target, "sharpening resources");
    auto* context = fixture.gpu.context.Get();
    draw_fullscreen(context, {vertex.Get(), photoreal.Get(), {input.Get(), nullptr, nullptr}, stage->view.Get(),
        constants.Get(), nullptr, width, height});
    auto graded = read_pixels(fixture.gpu, stage->texture.Get(), width, height);
    require(graded.has_value(), "read graded stage");
    auto staged = create_input(device, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT,
        graded->data(), static_cast<UINT>(width * sizeof(Pixel)));
    require(staged != nullptr, "stage input");
    draw_fullscreen(context, {vertex.Get(), finish.Get(), {staged.Get(), nullptr, nullptr}, target->view.Get(),
        constants.Get(), nullptr, width, height});
    auto output = read_pixels(fixture.gpu, target->texture.Get(), width, height);
    require(output.has_value(), "read sharpened output");
    return *output;
}

Config shipped_defaults() {
    std::ifstream file(NEURALFX_DEFAULT_INI);
    require(file.good(), "default INI");
    auto config = parse_config(file);
    config.photoreal.grain_strength = 0.0f;
    config.photoreal.lut_strength = 0.0f;
    return config;
}
}

void sharpening_budget_cases(Fixture& fixture) {
    std::vector<Pixel> source(width * height);
    for (UINT y = 0; y < height; ++y)
        for (UINT x = 0; x < width; ++x) {
            float value = texture_at(x, y);
            source[y * width + x] = {value, value, value, 1.0f};
        }
    auto config = shipped_defaults();
    auto neutral = config;
    neutral.photoreal.clarity = 0.0f;
    neutral.photoreal.photoreal_sharpness = 0.0f;
    neutral.photoreal.neural_strength = 0.0f;
    float baseline = micro_contrast(run_chain(fixture, neutral, source));
    float sharpened = micro_contrast(run_chain(fixture, config, source));
    float ratio = sharpened / baseline;
    require(ratio <= 1.10f, "default sharpening stays within a photographic budget (ratio " +
        std::to_string(ratio) + ")");
    require_above(ratio, 1.01f, "default sharpening still adds detail");
}
