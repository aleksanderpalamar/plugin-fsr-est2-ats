#pragma once

#include <dxgi.h>

namespace neuralfx {
void scene_feed_frame_end(IDXGISwapChain* swapchain) noexcept;
void scene_feed_present(IDXGISwapChain* swapchain) noexcept;
}
