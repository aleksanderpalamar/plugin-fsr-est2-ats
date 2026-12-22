#include "dxgi/scene_feed.hpp"
#include "common/logger.hpp"
#include "config/config.hpp"
#include "dxgi/swapchain_access.hpp"
#include "renderer/history_motion.hpp"
#include "temporal/scene_tracker.hpp"
#include "upscale/device_ownership.hpp"
#include "upscale/upscale_runtime.hpp"

namespace neuralfx {
namespace {
struct Feed {
    bool tried = false;
    bool active = false;
    Microsoft::WRL::ComPtr<ID3D11Device> device;
};

Feed& feed() noexcept {
    static Feed instance;
    return instance;
}

bool start(Feed& state, const SwapchainAccess& access) {
    state.tried = true;
    if (!needs_scene_capture(load_config().mode, upscale::upscale_active())) return false;
    if (!temporal::install_scene_hooks(access.context.Get())) {
        log("Neural history: the draw hooks are unavailable");
        return false;
    }
    temporal::scene_tracker().set_active(true);
    state.device = access.device;
    log("Neural history: capturing the game camera");
    return true;
}

void follow_device(Feed& state, const SwapchainAccess& access) noexcept {
    if (upscale::device_ownership(state.device.Get(), access.device.Get()) != upscale::DeviceOwnership::Replaced)
        return;
    temporal::scene_tracker().release_device_resources();
    state = {};
}
}

void scene_feed_frame_end(IDXGISwapChain* swapchain) noexcept {
    try {
        auto& state = feed();
        if (upscale::upscale_active() || (state.tried && !state.active)) return;
        auto access = access_swapchain(swapchain);
        if (!access) return;
        follow_device(state, *access);
        if (!state.tried) state.active = start(state, *access);
        if (state.active) temporal::scene_tracker().start_frame(access->backbuffer.Get());
    } catch (...) {
        log("Neural history: frame start failed");
    }
}

void scene_feed_present(IDXGISwapChain* swapchain) noexcept {
    auto& state = feed();
    if (!state.active || upscale::upscale_active()) return;
    auto access = access_swapchain(swapchain);
    if (!access || upscale::device_ownership(state.device.Get(), access->device.Get()) != upscale::DeviceOwnership::Same)
        return;
    temporal::scene_tracker().finish_frame(access->context.Get());
}
}
