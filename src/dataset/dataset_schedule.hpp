#pragma once

#include <chrono>
#include <optional>

namespace neuralfx::dataset {
class Schedule {
public:
    using Clock = std::chrono::steady_clock;

    Schedule(Clock::duration interval, unsigned limit) noexcept : interval_(interval), limit_(limit) {}
    bool due(Clock::time_point now) const noexcept;
    void record(Clock::time_point now) noexcept;
    unsigned taken() const noexcept { return taken_; }

private:
    Clock::duration interval_;
    unsigned limit_;
    unsigned taken_ = 0;
    std::optional<Clock::time_point> last_;
};
}
