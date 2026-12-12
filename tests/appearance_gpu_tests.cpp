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
    AppearancePass pass;
    auto sample = [&](float value, ID3D11ShaderResourceView* depth) {
        std::vector<Pixel> pixels(width * height, {value, value, value, 1.0f});
        auto input = create_input(device, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT,
            pixels.data(), static_cast<UINT>(width * sizeof(Pixel)));
        require(input != nullptr, "appearance input");
        FullscreenDraw frame{vertex.Get(), nullptr, {input.Get(), depth, nullptr},
            nullptr, nullptr, nullptr, width, height};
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
    float temporal = sample(0.42f, nullptr);
    pass.invalidate();
    float fresh = sample(0.42f, nullptr);
    require(temporal > first && temporal < fresh, "matching history softens the change");
    std::vector<float> sky(width * height, 1.0f);
    auto depth = create_input(device, width, height, DXGI_FORMAT_R32_FLOAT,
        sky.data(), static_cast<UINT>(width * sizeof(float)));
    require(depth != nullptr, "sky depth");
    require_near(sample(0.42f, depth.Get()), 0.0f, 1e-6f, "skip background");
    require_near(sample(0.42f, nullptr), fresh, 1e-6f, "depth loss clears history");
    pass.reset();
    require_near(sample(0.4f, nullptr), first, 1e-6f, "release and recreate targets");
}
