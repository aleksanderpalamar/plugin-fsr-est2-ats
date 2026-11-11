#pragma once

#include <dxgi1_4.h>

#include <cstdint>
#include <optional>

namespace neuralfx::performance {
std::optional<std::uint64_t> video_memory_in_use_mb(IDXGISwapChain* swapchain) noexcept;
}
