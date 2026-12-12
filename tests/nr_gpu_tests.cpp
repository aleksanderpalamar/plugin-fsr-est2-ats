#include "nr/session.hpp"
#include <wrl/client.h>

#include <chrono>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace {
using Microsoft::WRL::ComPtr;
constexpr UINT width = 1280;
constexpr UINT height = 720;
constexpr int skipped = 77;

struct Host {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<ID3D11Texture2D> source, readback;
    ComPtr<ID3D11ShaderResourceView> motion;
};

bool create_inputs(Host& host) {
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
        D3D11_SDK_VERSION, &host.device, nullptr, &host.context))) return false;
    D3D11_TEXTURE2D_DESC desc{width, height, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0},
        D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0};
    std::vector<UINT> pixels(width * height);
    for (UINT y = 0; y < height; ++y)
        for (UINT x = 0; x < width; ++x)
            pixels[y * width + x] = 0xff000000u | (x * 255 / width) |
                ((y * 255 / height) << 8) | (((x ^ y) & 255) << 16);
    D3D11_SUBRESOURCE_DATA data{pixels.data(), width * 4, 0};
    if (FAILED(host.device->CreateTexture2D(&desc, &data, &host.source))) return false;
    desc.Format = DXGI_FORMAT_R16G16_FLOAT;
    ComPtr<ID3D11Texture2D> motion;
    std::fill(pixels.begin(), pixels.end(), 0);
    if (FAILED(host.device->CreateTexture2D(&desc, &data, &motion)) ||
        FAILED(host.device->CreateShaderResourceView(motion.Get(), nullptr, &host.motion))) return false;
    desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    desc.BindFlags = 0;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    return SUCCEEDED(host.device->CreateTexture2D(&desc, nullptr, &host.readback));
}

float half_value(unsigned short bits) {
    unsigned exponent = (bits >> 10) & 31;
    float mantissa = static_cast<float>(bits & 1023) / 1024.f;
    if (exponent == 31 || (bits & 0x8000)) return -1;
    if (!exponent) return mantissa / 16384.f;
    return std::ldexp(1.f + mantissa, static_cast<int>(exponent) - 15);
}

int edited_pixels(Host& host, ID3D11ShaderResourceView* view) {
    ComPtr<ID3D11Resource> result;
    view->GetResource(&result);
    host.context->CopyResource(host.readback.Get(), result.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(host.context->Map(host.readback.Get(), 0, D3D11_MAP_READ, 0, &mapped))) return -1;
    int edited = 0;
    auto* start = static_cast<const unsigned char*>(mapped.pData);
    for (UINT y = 0; y < height; y += 8) {
        auto* row = reinterpret_cast<const unsigned short*>(start + y * mapped.RowPitch);
        for (UINT x = 0; x < width; x += 8) {
            auto red = half_value(row[x * 4]);
            if (red < 0 || row[x * 4 + 3] != 0x3c00) {
                host.context->Unmap(host.readback.Get(), 0);
                return -1;
            }
            if (std::abs(red - static_cast<float>(x * 255 / width) / 255.f) > .002f) ++edited;
        }
    }
    host.context->Unmap(host.readback.Get(), 0);
    return edited;
}
}

int main() {
    wchar_t directory[MAX_PATH]{};
    auto length = GetEnvironmentVariableW(L"NEURALFX_NR_TEST_DIR", directory, MAX_PATH);
    if (!length) return skipped;
    if (length >= MAX_PATH) return 1;
    Host host;
    if (!create_inputs(host)) return 1;
    auto path = std::filesystem::path(directory) / L"Rdna2NrRuntime.dll";
    auto bridge = neuralfx::nr::open_session(path, host.device.Get(), host.context.Get(), host.source.Get());
    if (!bridge) return 1;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(90);
    unsigned edited = 0;
    while (std::chrono::steady_clock::now() < deadline) {
        auto* motion = edited == 1 || edited == 2 ? host.motion.Get() : nullptr;
        auto* view = bridge->render(host.source.Get(), motion, .5f);
        if (!view) return 1;
        auto count = edited_pixels(host, view);
        if (count < 0) return 1;
        if (count > 64 && ++edited == 4) return 0;
        Sleep(16);
    }
    std::cerr << "No sustained NR edits detected before timeout\n";
    return 1;
}
