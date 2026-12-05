#include "renderer/context_state.hpp"

#include <d3d11_1.h>

namespace neuralfx {
namespace {
ConstantBinding read_pixel_constants(ID3D11DeviceContext* context) {
    ConstantBinding binding;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext1> extended;
    if (FAILED(context->QueryInterface(IID_PPV_ARGS(&extended)))) {
        context->PSGetConstantBuffers(0, 1, binding.buffer.GetAddressOf());
        return binding;
    }
    extended->PSGetConstantBuffers1(0, 1, binding.buffer.GetAddressOf(), &binding.first, &binding.count);
    binding.ranged = true;
    return binding;
}

void write_pixel_constants(ID3D11DeviceContext* context, const ConstantBinding& binding) {
    ID3D11Buffer* buffer = binding.buffer.Get();
    Microsoft::WRL::ComPtr<ID3D11DeviceContext1> extended;
    if (binding.ranged && SUCCEEDED(context->QueryInterface(IID_PPV_ARGS(&extended)))) {
        extended->PSSetConstantBuffers1(0, 1, &buffer, &binding.first, &binding.count);
        return;
    }
    context->PSSetConstantBuffers(0, 1, &buffer);
}
}

ContextState::ContextState(ID3D11DeviceContext* context) noexcept : context_(context) {
    if (!context_) return;
    ID3D11RenderTargetView* raw_targets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
    context_->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, raw_targets, depth_target_.GetAddressOf());
    for (UINT index = 0; index < D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT; ++index) targets_[index].Attach(raw_targets[index]);
    context_->OMGetBlendState(blend_.GetAddressOf(), blend_factor_, &sample_mask_);
    context_->OMGetDepthStencilState(depth_.GetAddressOf(), &stencil_reference_);
    context_->RSGetState(rasterizer_.GetAddressOf());
    context_->RSGetViewports(&viewport_count_, viewports_);
    context_->RSGetScissorRects(&scissor_count_, scissors_);
    context_->VSGetShader(vertex_.GetAddressOf(), nullptr, nullptr);
    context_->PSGetShader(pixel_.GetAddressOf(), nullptr, nullptr);
    context_->GSGetShader(geometry_.GetAddressOf(), nullptr, nullptr);
    context_->HSGetShader(hull_.GetAddressOf(), nullptr, nullptr);
    context_->DSGetShader(domain_.GetAddressOf(), nullptr, nullptr);
    ID3D11ShaderResourceView* raw_resources[3]{};
    context_->PSGetShaderResources(0, 3, raw_resources);
    for (UINT index = 0; index < 3; ++index) resources_[index].Attach(raw_resources[index]);
    context_->PSGetSamplers(0, 1, sampler_.GetAddressOf());
    constants_ = read_pixel_constants(context_.Get());
    context_->IAGetInputLayout(layout_.GetAddressOf());
    context_->IAGetPrimitiveTopology(&topology_);
}

ContextState::~ContextState() {
    if (!context_) return;
    ID3D11RenderTargetView* raw_targets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
    for (UINT index = 0; index < D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT; ++index) raw_targets[index] = targets_[index].Get();
    context_->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, raw_targets, depth_target_.Get());
    context_->OMSetBlendState(blend_.Get(), blend_factor_, sample_mask_);
    context_->OMSetDepthStencilState(depth_.Get(), stencil_reference_);
    context_->RSSetState(rasterizer_.Get());
    context_->RSSetViewports(viewport_count_, viewports_);
    context_->RSSetScissorRects(scissor_count_, scissors_);
    context_->VSSetShader(vertex_.Get(), nullptr, 0);
    context_->PSSetShader(pixel_.Get(), nullptr, 0);
    context_->GSSetShader(geometry_.Get(), nullptr, 0);
    context_->HSSetShader(hull_.Get(), nullptr, 0);
    context_->DSSetShader(domain_.Get(), nullptr, 0);
    ID3D11ShaderResourceView* raw_resources[3]{};
    for (UINT index = 0; index < 3; ++index) raw_resources[index] = resources_[index].Get();
    context_->PSSetShaderResources(0, 3, raw_resources);
    ID3D11SamplerState* sampler = sampler_.Get();
    context_->PSSetSamplers(0, 1, &sampler);
    write_pixel_constants(context_.Get(), constants_);
    context_->IASetInputLayout(layout_.Get());
    context_->IASetPrimitiveTopology(topology_);
}
}
