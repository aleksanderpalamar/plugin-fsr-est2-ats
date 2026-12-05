#include "dxgi/context_hook.hpp"
#include "scene_frame_fixture.hpp"
#include "temporal/scene_tracker.hpp"

#include <iostream>

using namespace scene_test;
namespace temporal = neuralfx::temporal;

namespace {
struct Host {
    Device gpu;
    Pipeline pipeline;
    Targets targets;
    ComPtr<ID3D11Texture2D> backbuffer;
};

CameraValues camera_values() {
    CameraValues values{};
    for (size_t index = 0; index < values.size(); ++index) values[index] = static_cast<float>(index) + 0.5f;
    return values;
}

bool create_host(HWND window, Host& host) {
    if (FAILED(create_device(window, host.gpu))) return false;
    if (!create_pipeline(host.gpu.device.Get(), host.pipeline)) return false;
    if (!create_targets(host.gpu.device.Get(), camera_values(), host.targets)) return false;
    bind_pipeline(host.gpu.context.Get(), host.pipeline);
    neuralfx::hook_context(host.gpu.swapchain.Get());
    if (!temporal::install_scene_hooks(host.gpu.context.Get())) return false;
    host.gpu.swapchain->GetBuffer(0, IID_PPV_ARGS(&host.backbuffer));
    return SUCCEEDED(host.gpu.device->CreateRenderTargetView(host.backbuffer.Get(), nullptr, &host.targets.output));
}

ComPtr<ID3D11Device> camera_device(Host& host) {
    auto& tracker = temporal::scene_tracker();
    tracker.start_frame(host.backbuffer.Get());
    game_frame(host.gpu, host.targets, true);
    auto sample = tracker.finish_frame(host.gpu.context.Get());
    ComPtr<ID3D11Device> device;
    if (sample.camera) sample.camera->GetDevice(&device);
    return device;
}
}

int main() {
    HWND window = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW, 0, 0, 32, 32,
        nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!window) return 1;
    temporal::scene_tracker().set_active(true);
    int result = 0;
    {
        Host first;
        if (!create_host(window, first)) result = 2;
        if (result == 0 && camera_device(first).Get() != first.gpu.device.Get()) result = 10;
    }
    temporal::scene_tracker().release_device_resources();
    Host second;
    if (result == 0 && !create_host(window, second)) result = 3;
    if (result == 0 && camera_device(second).Get() != second.gpu.device.Get()) {
        std::cerr << "camera capture still belongs to the first device\n";
        result = 11;
    }
    DestroyWindow(window);
    return result;
}
