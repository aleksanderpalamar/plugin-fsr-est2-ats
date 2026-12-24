#pragma once

#include <d3d11.h>
#include <array>
#include <optional>
#include <wrl/client.h>

namespace neuralfx {
class WeatherReadback {
public:
    std::optional<std::array<float, 4>> observe(ID3D11DeviceContext* context, ID3D11Texture2D* state) noexcept;
    void reset() noexcept;

private:
    std::optional<std::array<float, 4>> read(ID3D11DeviceContext* context) noexcept;
    bool prepare(ID3D11Texture2D* state) noexcept;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> staging_;
    unsigned frames_ = 0;
    bool pending_ = false;
};
}
