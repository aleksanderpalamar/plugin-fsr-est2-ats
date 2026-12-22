#include "renderer/weather_readback.hpp"

namespace neuralfx {
namespace {
constexpr unsigned interval_frames = 120;
}

bool WeatherReadback::prepare(ID3D11Texture2D* state) noexcept {
    if (staging_) return true;
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    state->GetDevice(&device);
    if (!device) return false;
    D3D11_TEXTURE2D_DESC description{};
    state->GetDesc(&description);
    description.Usage = D3D11_USAGE_STAGING;
    description.BindFlags = 0;
    description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    description.MiscFlags = 0;
    return SUCCEEDED(device->CreateTexture2D(&description, nullptr, &staging_));
}

std::optional<std::array<float, 4>> WeatherReadback::read(ID3D11DeviceContext* context) noexcept {
    D3D11_MAPPED_SUBRESOURCE mapped{};
    HRESULT result = context->Map(staging_.Get(), 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
    if (result == DXGI_ERROR_WAS_STILL_DRAWING) return std::nullopt;
    pending_ = false;
    if (FAILED(result)) return std::nullopt;
    const auto* values = static_cast<const float*>(mapped.pData);
    std::array<float, 4> condition{values[0], values[1], values[2], values[3]};
    context->Unmap(staging_.Get(), 0);
    return condition;
}

std::optional<std::array<float, 4>> WeatherReadback::observe(ID3D11DeviceContext* context,
    ID3D11Texture2D* state) noexcept {
    if (!context || !state) return std::nullopt;
    if (pending_) return read(context);
    if (++frames_ < interval_frames || !prepare(state)) return std::nullopt;
    frames_ = 0;
    context->CopyResource(staging_.Get(), state);
    pending_ = true;
    return std::nullopt;
}

void WeatherReadback::reset() noexcept {
    staging_.Reset();
    frames_ = 0;
    pending_ = false;
}
}
