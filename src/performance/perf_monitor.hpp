#pragma once

#include <dxgi.h>

namespace neuralfx::performance {
void perf_present(IDXGISwapChain* swapchain) noexcept;
}
