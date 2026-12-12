#include "renderer/engine_motion.hpp"

namespace neuralfx {
using Microsoft::WRL::ComPtr;

ComPtr<ID3D11ShaderResourceView> consume_engine_motion(ID3D11Texture2D* backbuffer) noexcept {
    if (!backbuffer) return {};
    ComPtr<IUnknown> source;
    UINT bytes = sizeof(IUnknown*);
    if (FAILED(backbuffer->GetPrivateData(motion_pixels_current_to_previous, &bytes,
        source.GetAddressOf()))) return {};
    if (FAILED(submit_engine_motion(backbuffer, nullptr)) || !source) return {};
    ComPtr<ID3D11ShaderResourceView> view;
    if (FAILED(source.As(&view))) return {};
    D3D11_SHADER_RESOURCE_VIEW_DESC srv{};
    view->GetDesc(&srv);
    if (srv.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D || srv.Texture2D.MostDetailedMip != 0)
        return {};
    if (srv.Format != DXGI_FORMAT_R16G16_FLOAT && srv.Format != DXGI_FORMAT_R32G32_FLOAT) return {};

    ComPtr<ID3D11Resource> resource;
    view->GetResource(&resource);
    ComPtr<ID3D11Texture2D> texture;
    if (!resource || FAILED(resource.As(&texture)) || texture.Get() == backbuffer) return {};
    ComPtr<ID3D11Device> owner;
    ComPtr<ID3D11Device> expected;
    texture->GetDevice(&owner);
    backbuffer->GetDevice(&expected);
    if (owner.Get() != expected.Get()) return {};
    D3D11_TEXTURE2D_DESC input{}, output{};
    texture->GetDesc(&input);
    backbuffer->GetDesc(&output);
    if (input.Width != output.Width || input.Height != output.Height ||
        input.ArraySize != 1 || input.SampleDesc.Count != 1) return {};
    return view;
}
}
