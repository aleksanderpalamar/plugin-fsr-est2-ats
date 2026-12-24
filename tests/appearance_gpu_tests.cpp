#include "renderer/engine_motion.hpp"
#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"
#include "renderer/appearance_pass.hpp"
#include "screen_space_pass_fixture.hpp"

using namespace neuralfx;
using namespace neuralfx::testing;

void appearance_cases(Fixture& fixture) {
    auto& gpu = fixture.gpu;
    auto* device = gpu.device.Get();
    auto* context = gpu.context.Get();
    auto file = module_directory() / L"NeuralFX" / L"shaders" / L"fullscreen.hlsl";
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> copy;
    require(SUCCEEDED(create_vertex_shader(device, file, "VSMain", vertex)), "vertex shader");
    require(SUCCEEDED(create_pixel_shader(device, file, "CopyMain", copy)), "copy shader");
    auto target = create_float_target(device, width, height);
    require(target.has_value(), "float target");
    auto constants = constants_for(settings_for(Projection{}));
    D3D11_SAMPLER_DESC desc{};
    desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    desc.MaxLOD = D3D11_FLOAT32_MAX;
    ComPtr<ID3D11SamplerState> sampler;
    require(SUCCEEDED(device->CreateSamplerState(&desc, &sampler)), "history sampler");
    std::vector<float> vectors(width * height * 2, 0.0f);
    auto motion = create_input(device, width, height, DXGI_FORMAT_R32G32_FLOAT,
        vectors.data(), static_cast<UINT>(width * 2 * sizeof(float)));
    auto* buffer = target->texture.Get();
    require(motion && SUCCEEDED(submit_engine_motion(buffer, motion.Get())), "submit motion");
    require(consume_engine_motion(buffer).Get() == motion.Get(), "motion accepted");
    require(!consume_engine_motion(buffer), "motion expires after one use");
    bool supplied = false;
    AppearancePass pass;
    bool patch = false;
    auto sample = [&](float value, ID3D11ShaderResourceView* depth) {
        std::vector<Pixel> pixels(width * height, {value, value, value, 1.0f});
        if (patch) {
            for (unsigned y = 0; y < 3; ++y)
                for (unsigned x = 10; x <= 14; ++x)
                    pixels[y * width + x] = {0.4f, 0.4f, 0.4f, 1.0f};
        }
        auto input = create_input(device, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT,
            pixels.data(), static_cast<UINT>(width * sizeof(Pixel)));
        require(input != nullptr, "appearance input");
        FullscreenDraw frame{vertex.Get(), nullptr, {input.Get(), depth, nullptr,
            supplied ? motion.Get() : nullptr}, nullptr, nullptr, sampler.Get(), width, height};
        auto* result = pass.render(device, context, frame, constants);
        require(result != nullptr, "appearance pass");
        draw_fullscreen(context, {vertex.Get(), copy.Get(), {result, nullptr, nullptr},
            target->view.Get(), nullptr, nullptr, width, height});
        auto output = read_pixels(gpu, target->texture.Get(), width, height);
        require(output.has_value(), "read appearance");
        return output->front()[0];
    };
    float first = sample(0.4f, nullptr);
    require_above(first, 0.001f, "metal receives light");
    float missing = sample(0.42f, nullptr);
    pass.invalidate();
    supplied = true;
    sample(0.4f, nullptr);
    float temporal = sample(0.42f, nullptr);
    pass.invalidate();
    float fresh = sample(0.42f, nullptr);
    require_near(missing, fresh, 1e-6f, "missing native motion bypasses history");
    require(temporal > first && temporal < fresh, "matching history softens the change");
    pass.invalidate();
    patch = true;
    sample(0.42f, nullptr);
    patch = false;
    vectors[0] = 12.0f;
    motion = create_input(device, width, height, DXGI_FORMAT_R32G32_FLOAT,
        vectors.data(), static_cast<UINT>(width * 2 * sizeof(float)));
    require(motion != nullptr, "object motion view");
    require_near(sample(0.42f, nullptr), temporal, 1e-5f, "reproject twelve pixels to the right");
    pass.invalidate();
    patch = true;
    sample(0.42f, nullptr);
    patch = false;
    std::vector<float> scaled(width * 2 * height * 2 * 2, 0.0f);
    for (size_t index = 0; index < scaled.size(); index += 2) scaled[index] = 24.0f;
    motion = create_input(device, width * 2, height * 2, DXGI_FORMAT_R32G32_FLOAT,
        scaled.data(), static_cast<UINT>(width * 2 * 2 * sizeof(float)));
    require(motion != nullptr, "scaled motion view");
    require_near(sample(0.42f, nullptr), temporal, 1e-5f, "scene-resolution motion is converted to output pixels");
    pass.invalidate();
    patch = true;
    sample(0.42f, nullptr);
    patch = false;
    vectors[0] = -12.0f;
    motion = create_input(device, width, height, DXGI_FORMAT_R32G32_FLOAT,
        vectors.data(), static_cast<UINT>(width * 2 * sizeof(float)));
    require(motion != nullptr, "out of bounds motion view");
    require_near(sample(0.42f, nullptr), fresh, 1e-6f, "out of frame bypasses history");
    std::vector<float> sky(width * height, 1.0f);
    auto depth = create_input(device, width, height, DXGI_FORMAT_R32_FLOAT,
        sky.data(), static_cast<UINT>(width * sizeof(float)));
    require(depth != nullptr, "sky depth");
    require(SUCCEEDED(submit_engine_motion(buffer, depth.Get())), "submit wrong format");
    require(!consume_engine_motion(buffer), "reject depth as motion");
    require_near(sample(0.42f, depth.Get()), 0.0f, 1e-6f, "skip background");
    require_near(sample(0.42f, nullptr), fresh, 1e-6f, "depth loss clears history");
    pass.reset();
    require_near(sample(0.4f, nullptr), first, 1e-6f, "release and recreate targets");
}
