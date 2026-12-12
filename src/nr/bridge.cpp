#include "nr/bridge.hpp"

namespace neuralfx::nr {
using Microsoft::WRL::ComPtr;

std::unique_ptr<Session> open_session(const std::filesystem::path& path, ID3D11Device* host,
    ID3D11DeviceContext* context, ID3D11Texture2D* source) {
    if (!host || !context || !source || !path.is_absolute()) return nullptr;
    auto bridge = std::make_unique<Bridge>();
    if (!bridge->open(path, host, context, source)) return nullptr;
    return bridge;
}

bool Bridge::connect(ID3D11Device* device, ID3D11DeviceContext* context) {
    ComPtr<IDXGIDevice> dxgi;
    ComPtr<IDXGIAdapter> adapter;
    if (FAILED(device->QueryInterface(IID_PPV_ARGS(&host_))) ||
        FAILED(context->QueryInterface(IID_PPV_ARGS(&context_))) ||
        FAILED(host_.As(&dxgi)) || FAILED(dxgi->GetAdapter(&adapter))) return false;
    if (FAILED(host_->CreateFence(0, D3D11_FENCE_FLAG_SHARED, IID_PPV_ARGS(&fence_)))) return false;
    HANDLE handle{};
    if (FAILED(fence_->CreateSharedHandle(nullptr, GENERIC_ALL, nullptr, &handle))) return false;
    gpu_ = upscale::Dx12Context::create(adapter.Get(), handle);
    CloseHandle(handle);
    return gpu_ != nullptr;
}

bool Bridge::open(const std::filesystem::path& path, ID3D11Device* host,
    ID3D11DeviceContext* context, ID3D11Texture2D* source) {
    if (!connect(host, context)) return false;
    D3D11_TEXTURE2D_DESC desc{};
    source->GetDesc(&desc);
    auto format = desc.Format;
    if (format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB) format = DXGI_FORMAT_B8G8R8A8_UNORM;
    if (format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) format = DXGI_FORMAT_R8G8B8A8_UNORM;
    color_ = upscale::create_shared_texture(host, gpu_->device(), format, desc.Width, desc.Height, 0);
    output_ = upscale::create_shared_texture(host, gpu_->device(), DXGI_FORMAT_R16G16B16A16_FLOAT,
        desc.Width, desc.Height, 0);
    if (!color_ || !output_ || FAILED(host->CreateShaderResourceView(output_->host.Get(), nullptr, &view_)))
        return false;
    return runtime_.open(path, gpu_->device(), gpu_->queue());
}

bool Bridge::copy_motion(ID3D11ShaderResourceView* view) {
    D3D11_SHADER_RESOURCE_VIEW_DESC desc{};
    view->GetDesc(&desc);
    if (!motion_ || motion_->format != desc.Format) {
        invalidate();
        motion_ = upscale::create_shared_texture(host_.Get(), gpu_->device(), desc.Format,
            color_->width, color_->height, 0);
    }
    if (!motion_) return false;
    ComPtr<ID3D11Resource> source;
    view->GetResource(&source);
    if (!source) return false;
    context_->CopySubresourceRegion(motion_->host.Get(), 0, 0, 0, 0, source.Get(), 0, nullptr);
    return true;
}

Submission Bridge::submit(ID3D12Resource* result) {
    const auto desc = result->GetDesc();
    if (desc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || desc.Width != output_->width ||
        desc.Height != output_->height || desc.Format != output_->format || desc.SampleDesc.Count != 1 ||
        desc.MipLevels != 1 || desc.DepthOrArraySize != 1) return Submission::Rejected;
    auto* destination = output_->device.Get();
    constexpr auto read = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    constexpr auto common = D3D12_RESOURCE_STATE_COMMON;
    gpu_->transition(result, read, D3D12_RESOURCE_STATE_COPY_SOURCE);
    gpu_->transition(destination, common, D3D12_RESOURCE_STATE_COPY_DEST);
    gpu_->list()->CopyResource(destination, result);
    gpu_->transition(destination, D3D12_RESOURCE_STATE_COPY_DEST, common);
    gpu_->transition(result, D3D12_RESOURCE_STATE_COPY_SOURCE, read);
    if (gpu_->submit(sequence_)) return Submission::Complete;
    return gpu_->submission_pending() ? Submission::InFlight : Submission::Rejected;
}

ID3D11ShaderResourceView* Bridge::render(ID3D11Texture2D* source,
    ID3D11ShaderResourceView* motion, float strength) {
    Frame frame;
    frame.list = gpu_->list();
    frame.width = color_->width;
    frame.height = color_->height;
    frame.color = color_->device.Get();
    context_->CopyResource(color_->host.Get(), source);
    if (motion && copy_motion(motion)) frame.motion = motion_->device.Get();
    if (FAILED(context_->Signal(fence_.Get(), ++sequence_))) return nullptr;
    context_->Flush();
    bool ok = dispatch_.run(runtime_.api(), runtime_.session(), gpu_->queue(), frame, strength,
        [this](void* result) { return submit(static_cast<ID3D12Resource*>(result)); });
    return ok ? view_.Get() : nullptr;
}
}
