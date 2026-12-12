#include "renderer/appearance_pass.hpp"
#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"

namespace neuralfx {
HRESULT AppearancePass::initialize(ID3D11Device* device, UINT width, UINT height) {
    auto file = module_directory() / L"NeuralFX" / L"shaders" / L"appearance.hlsl";
    HRESULT result = create_pixel_shader(device, file, "AppearanceMain", shader_);
    if (FAILED(result)) return result;
    D3D11_BUFFER_DESC buffer{};
    buffer.ByteWidth = sizeof(ScreenSpaceConstants);
    buffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    result = device->CreateBuffer(&buffer, nullptr, &constants_);
    if (FAILED(result)) return result;

    D3D11_TEXTURE2D_DESC description{};
    description.Width = width;
    description.Height = height;
    description.MipLevels = 1;
    description.ArraySize = 1;
    description.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    description.SampleDesc.Count = 1;
    description.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    for (auto& target : targets_) {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        result = device->CreateTexture2D(&description, nullptr, &texture);
        if (FAILED(result)) return result;
        result = device->CreateRenderTargetView(texture.Get(), nullptr, &target.output);
        if (FAILED(result)) return result;
        result = device->CreateShaderResourceView(texture.Get(), nullptr, &target.input);
        if (FAILED(result)) return result;
    }
    log("Neural appearance ready");
    return S_OK;
}

ID3D11ShaderResourceView* AppearancePass::render(ID3D11Device* device,
    ID3D11DeviceContext* context, const FullscreenDraw& frame, ScreenSpaceConstants parameters) {
    if (failed_) return nullptr;
    if (!shader_ && FAILED(initialize(device, frame.width, frame.height))) {
        reset();
        failed_ = true;
        log("Neural appearance unavailable; continuing without it");
        return nullptr;
    }
    auto source = frame.inputs[3] ? Feed::Present : Feed::Missing;
    if (source != feed_) {
        log(source == Feed::Present ? "NativeMotion engine input received"
            : "NativeMotion unavailable; neural history bypassed");
        feed_ = source;
    }
    bool depth = frame.inputs[1] != nullptr;
    bool reuse = valid_ && had_depth_ == depth && frame.inputs[3] && frame.sampler;
    parameters.appearance_depth = depth;
    parameters.appearance_history = reuse;
    context->UpdateSubresource(constants_.Get(), 0, nullptr, &parameters, 0, 0);
    auto draw = frame;
    draw.constants = constants_.Get();
    draw.pixel = shader_.Get();
    draw.inputs[2] = reuse ? targets_[1 - next_].input.Get() : nullptr;
    draw.output = targets_[next_].output.Get();
    draw_fullscreen(context, draw);
    auto* result = targets_[next_].input.Get();
    next_ = 1 - next_;
    valid_ = true;
    had_depth_ = depth;
    return result;
}

void AppearancePass::reset() noexcept {
    targets_ = {};
    constants_.Reset();
    shader_.Reset();
    next_ = 0;
    valid_ = false;
    feed_ = Feed::Unknown;
    failed_ = false;
}
}
