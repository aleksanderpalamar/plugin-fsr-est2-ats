#pragma once

#include <d3d11.h>
#include <array>
#include <filesystem>
#include <wrl/client.h>

namespace neuralfx {
struct WetReflectionInputs {
    ID3D11VertexShader* vertex = nullptr;
    ID3D11ShaderResourceView* color = nullptr;
    ID3D11ShaderResourceView* depth = nullptr;
    ID3D11ShaderResourceView* weather = nullptr;
    ID3D11Buffer* constants = nullptr;
    UINT width = 0;
    UINT height = 0;
};

class WetReflectionPass {
public:
    HRESULT initialize(ID3D11Device* device, const std::filesystem::path& shader_directory);
    ID3D11ShaderResourceView* render(ID3D11DeviceContext* context, const WetReflectionInputs& inputs) noexcept;
    void reset() noexcept;

private:
    struct Target {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> output;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> input;
    };

    bool ensure_targets(UINT width, UINT height) noexcept;
    void draw(ID3D11DeviceContext* context, const WetReflectionInputs& inputs, ID3D11PixelShader* shader,
        ID3D11ShaderResourceView* source, const Target& target) noexcept;

    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> trace_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> horizontal_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> vertical_;
    std::array<Target, 2> targets_;
    UINT width_ = 0;
    UINT height_ = 0;
};
}
