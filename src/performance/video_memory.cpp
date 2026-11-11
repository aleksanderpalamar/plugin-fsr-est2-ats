#include "performance/video_memory.hpp"

#include <wrl/client.h>

namespace neuralfx::performance {
namespace {
constexpr std::uint64_t bytes_per_megabyte = 1024 * 1024;
}

std::optional<std::uint64_t> video_memory_in_use_mb(IDXGISwapChain* swapchain) noexcept {
    using Microsoft::WRL::ComPtr;
    ComPtr<IDXGIDevice> device;
    if (!swapchain || FAILED(swapchain->GetDevice(IID_PPV_ARGS(&device)))) return std::nullopt;
    ComPtr<IDXGIAdapter> adapter;
    if (FAILED(device->GetAdapter(&adapter))) return std::nullopt;
    ComPtr<IDXGIAdapter3> adapter3;
    if (FAILED(adapter.As(&adapter3))) return std::nullopt;
    DXGI_QUERY_VIDEO_MEMORY_INFO info{};
    if (FAILED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info))) return std::nullopt;
    return info.CurrentUsage / bytes_per_megabyte;
}
}
