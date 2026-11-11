#pragma once

#include <cstdint>
#include <string>

namespace neuralfx::performance {
class CostStats {
public:
    void add(double milliseconds) noexcept;
    void clear() noexcept;
    std::uint64_t count() const noexcept { return count_; }
    double mean_ms() const noexcept { return count_ ? total_ms_ / static_cast<double>(count_) : 0.0; }
    double max_ms() const noexcept { return max_ms_; }

private:
    std::uint64_t count_ = 0;
    double total_ms_ = 0.0;
    double max_ms_ = 0.0;
};

std::string cost_line(const char* name, const CostStats& cost);
}
