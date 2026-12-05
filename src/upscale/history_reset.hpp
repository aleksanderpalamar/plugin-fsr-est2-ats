#pragma once

#include "temporal/camera_continuity.hpp"
#include "temporal/jitter_tracker.hpp"

namespace neuralfx::upscale {
struct ResolveStep {
    temporal::SyncResult sync = temporal::SyncResult::Lost;
    float move_m = 0.0f;
    float turn_deg = 0.0f;
};

bool invalidates_history(const ResolveStep& step, temporal::JumpLimits limits = {}) noexcept;
}
