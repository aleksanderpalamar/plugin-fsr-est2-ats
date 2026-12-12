#pragma once

#include <d3d11.h>
#include <wrl/client.h>

namespace neuralfx {
inline constexpr GUID motion_pixels_current_to_previous{
    0xb9c8ac4d, 0x368d, 0x45cc, {0xb9, 0xa4, 0x82, 0xe9, 0x07, 0x21, 0xb7, 0xb3}};

inline HRESULT submit_engine_motion(ID3D11Texture2D* backbuffer, ID3D11ShaderResourceView* view) noexcept {
    if (!backbuffer) return E_POINTER;
    return backbuffer->SetPrivateDataInterface(motion_pixels_current_to_previous, view);
}

Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> consume_engine_motion(ID3D11Texture2D* backbuffer) noexcept;
}
