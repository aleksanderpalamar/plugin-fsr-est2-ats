#include "dataset/dataset_schedule.hpp"

namespace neuralfx::dataset {
bool Schedule::due(Clock::time_point now) const noexcept {
    if (taken_ >= limit_) return false;
    return !last_ || now - *last_ >= interval_;
}

void Schedule::record(Clock::time_point now) noexcept {
    last_ = now;
    ++taken_;
}
}
