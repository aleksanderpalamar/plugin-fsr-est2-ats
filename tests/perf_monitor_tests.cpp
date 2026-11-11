#include "common/logger.hpp"
#include "performance/perf_monitor.hpp"

#include <d3d11.h>
#include <wrl/client.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>

using Microsoft::WRL::ComPtr;

namespace {
constexpr int frames_for_one_window = 1210;

std::string log_text() {
    std::ifstream stream(neuralfx::module_directory() / L"NeuralFX" / L"logs" / L"neuralfx.log");
    std::ostringstream text;
    text << stream.rdbuf();
    return text.str();
}

bool create_swapchain(HWND window, ComPtr<IDXGISwapChain>& swapchain) {
    DXGI_SWAP_CHAIN_DESC description{};
    description.BufferDesc = {64, 64, {60, 1}, DXGI_FORMAT_B8G8R8A8_UNORM};
    description.SampleDesc = {1, 0};
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.BufferCount = 1;
    description.OutputWindow = window;
    description.Windowed = TRUE;
    ComPtr<ID3D11Device> device;
    for (auto type : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP})
        if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr, type, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
                &description, &swapchain, &device, nullptr, nullptr)))
            return true;
    return false;
}
}

int main() {
    HWND window = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, nullptr, nullptr,
        GetModuleHandleW(nullptr), nullptr);
    ComPtr<IDXGISwapChain> swapchain;
    if (!window || !create_swapchain(window, swapchain)) return 1;
    neuralfx::performance::perf_present(nullptr);
    for (int frame = 0; frame < frames_for_one_window; ++frame) {
        neuralfx::performance::perf_present(swapchain.Get());
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    auto text = log_text();
    auto line = text.find("Perf window frames=1200");
    if (line == std::string::npos) return 2;
    for (const char* part : {"fps=", "p95_ms=", "p99_ms=", "low1_fps=", "upscale_mode=", "upscale_quality=",
             "output=64x64", "vram_mb="})
        if (text.find(part, line) == std::string::npos) return 3;
    DestroyWindow(window);
    return 0;
}
