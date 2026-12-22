#pragma once

#include <d3d11.h>
#include <array>
#include <filesystem>
#include <wrl/client.h>

namespace neuralfx {
struct WeatherInputs {
    ID3D11VertexShader* vertex = nullptr;
    ID3D11ShaderResourceView* color = nullptr;
    ID3D11ShaderResourceView* depth = nullptr;
    ID3D11Buffer* constants = nullptr;
};

struct WeatherState {
    ID3D11ShaderResourceView* view = nullptr;
    ID3D11Texture2D* texture = nullptr;
};

class WeatherPass {
public:
    static constexpr UINT grid_width = 64;
    static constexpr UINT grid_height = 36;
    static constexpr UINT state_width = 2;

    HRESULT initialize(ID3D11Device* device, const std::filesystem::path& shader_directory);
    WeatherState render(ID3D11DeviceContext* context, const WeatherInputs& inputs) noexcept;
    void reset() noexcept;

private:
    struct Target {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> output;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> input;
    };

    static HRESULT create_target(ID3D11Device* device, UINT width, UINT height, Target& target);

    Microsoft::WRL::ComPtr<ID3D11PixelShader> cells_shader_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> state_shader_;
    Target cells_;
    std::array<Target, 2> states_;
    unsigned next_ = 0;
};
}
