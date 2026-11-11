#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace neuralfx::performance {
struct FrameTimeSummary {
    std::size_t frames = 0;
    double mean_ms = 0.0;
    double fps = 0.0;
    double p50_ms = 0.0;
    double p95_ms = 0.0;
    double p99_ms = 0.0;
    double max_ms = 0.0;
    double low1_fps = 0.0;
};

class FrameTimeWindow {
public:
    explicit FrameTimeWindow(std::size_t capacity);
    bool add(double interval_ms);
    FrameTimeSummary summarize() const;
    void clear() noexcept;

private:
    std::size_t capacity_;
    std::vector<double> intervals_;
};

std::string frame_time_line(const FrameTimeSummary& summary);
}
