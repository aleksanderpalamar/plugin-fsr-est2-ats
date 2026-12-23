#pragma once

#include "renderer/screen_space_constants.hpp"
#include "renderer/weather_log.hpp"
#include "renderer/weather_pass.hpp"
#include "renderer/weather_readback.hpp"
#include "renderer/wet_reflection_pass.hpp"

#include <d3d11.h>
#include <filesystem>
#include <wrl/client.h>

namespace neuralfx {
struct ScreenSpaceTargets {
    ID3D11ShaderResourceView* color = nullptr;
    ID3D11ShaderResourceView* depth = nullptr;
    ID3D11RenderTargetView* output = nullptr;
    UINT width = 0;
    UINT height = 0;
    ID3D11ShaderResourceView* weather = nullptr;
};

class ScreenSpacePass {
public:
    HRESULT initialize(ID3D11Device* device, const std::filesystem::path& shader_directory);
    void render(ID3D11DeviceContext* context, const ScreenSpaceTargets& targets,
        const ScreenSpaceConstants& constants) noexcept;
    void reset() noexcept;

private:
    ID3D11ShaderResourceView* recognize_weather(ID3D11DeviceContext* context,
        const ScreenSpaceTargets& targets) noexcept;

    WeatherPass weather_;
    WeatherReadback readback_;
    WeatherLog weather_log_;
    WetReflectionPass wet_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> constants_;
};
}
