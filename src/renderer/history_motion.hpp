#pragma once

#include "config/config.hpp"
#include "temporal/projection_jitter.hpp"

#include <optional>

namespace neuralfx {
enum class HistoryMotion { None, Engine, Camera };

HistoryMotion choose_history_motion(bool engine, std::optional<temporal::RenderSize> scene) noexcept;
bool needs_scene_capture(TestMode mode, bool upscaling) noexcept;
}
