#pragma once

#include "renderer/fullscreen_draw.hpp"
#include "renderer/screen_space_constants.hpp"

#include <array>
#include <wrl/client.h>

namespace neuralfx {
class AppearancePass {
public:
    ID3D11ShaderResourceView* render(ID3D11Device* device, ID3D11DeviceContext* context,
        const FullscreenDraw& frame, ScreenSpaceConstants parameters);
    void invalidate() noexcept { valid_ = false; }
    void reset() noexcept;

private:
    struct Target {
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> output;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> input;
    };

    HRESULT initialize(ID3D11Device* device, UINT width, UINT height);
    std::array<Target, 2> targets_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> shader_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> constants_;
    unsigned next_ = 0;
    bool valid_ = false;
    bool had_depth_ = false;
    enum class Feed { Unknown, Missing, Present };
    Feed feed_ = Feed::Unknown;
    bool failed_ = false;
};
}
