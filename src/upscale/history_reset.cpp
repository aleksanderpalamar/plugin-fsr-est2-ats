#include "upscale/history_reset.hpp"

namespace neuralfx::upscale {
bool invalidates_history(const ResolveStep& step, temporal::JumpLimits limits) noexcept {
    if (step.sync != temporal::SyncResult::Confirmed) return true;
    return step.move_m > limits.distance_m || step.turn_deg > limits.angle_deg;
}
}
