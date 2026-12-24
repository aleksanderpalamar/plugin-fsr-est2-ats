#include "renderer/history_motion.hpp"

namespace neuralfx {
HistoryMotion choose_history_motion(bool engine, std::optional<temporal::RenderSize> scene) noexcept {
    if (engine) return HistoryMotion::Engine;
    if (!scene || scene->width == 0 || scene->height == 0) return HistoryMotion::None;
    return HistoryMotion::Camera;
}

bool needs_scene_capture(TestMode mode, bool upscaling) noexcept {
    if (upscaling) return false;
    return mode == TestMode::Photoreal || mode == TestMode::Raytracing;
}
}
