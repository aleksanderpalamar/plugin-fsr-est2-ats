#include "renderer/wet_reflection_pass.hpp"
#include "renderer/fullscreen_draw.hpp"
#include "gpu/shader_compiler.hpp"

namespace neuralfx {
namespace {
UINT half(UINT size) noexcept {
    return (size + 1) / 2;
}
}

HRESULT WetReflectionPass::initialize(ID3D11Device* device, const std::filesystem::path& shader_directory) {
    reset();
    if (!device) return E_POINTER;
    auto file = shader_directory / L"wet_reflection.hlsl";
    HRESULT result = create_pixel_shader(device, file, "WetTraceMain", trace_);
    if (SUCCEEDED(result)) result = create_pixel_shader(device, file, "WetBlurHorizontalMain", horizontal_);
    if (SUCCEEDED(result)) result = create_pixel_shader(device, file, "WetBlurVerticalMain", vertical_);
    if (FAILED(result)) {
        reset();
        return result;
    }
    device_ = device;
    return S_OK;
}

bool WetReflectionPass::ensure_targets(UINT width, UINT height) noexcept {
    if (targets_[0].input && width == width_ && height == height_) return true;
    targets_ = {};
    width_ = height_ = 0;
    D3D11_TEXTURE2D_DESC description{};
    description.Width = half(width);
    description.Height = half(height);
    description.MipLevels = 1;
    description.ArraySize = 1;
    description.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    description.SampleDesc.Count = 1;
    description.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    for (auto& target : targets_) {
        if (FAILED(device_->CreateTexture2D(&description, nullptr, &target.texture))
            || FAILED(device_->CreateRenderTargetView(target.texture.Get(), nullptr, &target.output))
            || FAILED(device_->CreateShaderResourceView(target.texture.Get(), nullptr, &target.input))) {
            targets_ = {};
            return false;
        }
    }
    width_ = width;
    height_ = height;
    return true;
}

void WetReflectionPass::draw(ID3D11DeviceContext* context, const WetReflectionInputs& inputs,
    ID3D11PixelShader* shader, ID3D11ShaderResourceView* source, const Target& target) noexcept {
    draw_fullscreen(context, {inputs.vertex, shader, {inputs.color, inputs.depth, inputs.weather, source},
        target.output.Get(), inputs.constants, nullptr, half(inputs.width), half(inputs.height)});
}

ID3D11ShaderResourceView* WetReflectionPass::render(ID3D11DeviceContext* context,
    const WetReflectionInputs& inputs) noexcept {
    if (!context || !device_ || !inputs.color || !inputs.depth || inputs.width == 0 || inputs.height == 0)
        return nullptr;
    if (!ensure_targets(inputs.width, inputs.height)) return nullptr;
    draw(context, inputs, trace_.Get(), nullptr, targets_[0]);
    draw(context, inputs, horizontal_.Get(), targets_[0].input.Get(), targets_[1]);
    draw(context, inputs, vertical_.Get(), targets_[1].input.Get(), targets_[0]);
    return targets_[0].input.Get();
}

void WetReflectionPass::reset() noexcept {
    targets_ = {};
    width_ = height_ = 0;
    vertical_.Reset();
    horizontal_.Reset();
    trace_.Reset();
    device_.Reset();
}
}
