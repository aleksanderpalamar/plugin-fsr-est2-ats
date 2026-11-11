#include "performance/perf_monitor.hpp"
#include "common/logger.hpp"
#include "config/config.hpp"
#include "performance/frame_time_stats.hpp"
#include "performance/video_memory.hpp"
#include "upscale/quality_profile.hpp"

#include <chrono>
#include <optional>
#include <string>

namespace neuralfx::performance {
namespace {
using Clock = std::chrono::steady_clock;

constexpr std::size_t window_frames = 1200;

struct Monitor {
    FrameTimeWindow window{window_frames};
    std::optional<Clock::time_point> last;
    std::string tags;
};

Monitor& monitor() noexcept {
    static Monitor instance;
    return instance;
}

const char* mode_name(upscale::UpscaleMode mode) noexcept {
    switch (mode) {
    case upscale::UpscaleMode::Strict: return "strict";
    case upscale::UpscaleMode::Auto: return "auto";
    case upscale::UpscaleMode::Off: break;
    }
    return "off";
}

std::string tags_from_config() {
    auto config = load_config();
    return std::string(" upscale_mode=") + mode_name(config.upscale_mode) +
        " upscale_quality=" + upscale::profile_name(config.upscale_quality);
}

std::string output_text(IDXGISwapChain* swapchain) {
    DXGI_SWAP_CHAIN_DESC description{};
    if (FAILED(swapchain->GetDesc(&description))) return "unknown";
    return std::to_string(description.BufferDesc.Width) + "x" + std::to_string(description.BufferDesc.Height);
}

std::string vram_text(IDXGISwapChain* swapchain) {
    auto megabytes = video_memory_in_use_mb(swapchain);
    return megabytes ? std::to_string(*megabytes) : "unavailable";
}

void report(Monitor& state, IDXGISwapChain* swapchain) {
    if (state.tags.empty()) state.tags = tags_from_config();
    log("Perf window " + frame_time_line(state.window.summarize()) + state.tags +
        " output=" + output_text(swapchain) + " vram_mb=" + vram_text(swapchain));
    state.window.clear();
}
}

void perf_present(IDXGISwapChain* swapchain) noexcept {
    try {
        auto& state = monitor();
        auto now = Clock::now();
        auto previous = state.last;
        state.last = now;
        if (!previous || !swapchain) return;
        double interval = std::chrono::duration<double, std::milli>(now - *previous).count();
        if (state.window.add(interval)) report(state, swapchain);
    } catch (...) {
    }
}
}
