#include "performance/cost_stats.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace neuralfx::performance {
void CostStats::add(double milliseconds) noexcept {
    if (!std::isfinite(milliseconds) || milliseconds < 0.0) return;
    ++count_;
    total_ms_ += milliseconds;
    max_ms_ = std::max(max_ms_, milliseconds);
}

void CostStats::clear() noexcept {
    count_ = 0;
    total_ms_ = 0.0;
    max_ms_ = 0.0;
}

std::string cost_line(const char* name, const CostStats& cost) {
    char text[96];
    std::snprintf(text, sizeof(text), " frames=%llu mean_ms=%.3f max_ms=%.3f",
        static_cast<unsigned long long>(cost.count()), cost.mean_ms(), cost.max_ms());
    return std::string(name) + text;
}
}
