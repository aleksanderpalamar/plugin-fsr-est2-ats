#include "performance/frame_time_stats.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <numeric>

namespace neuralfx::performance {
namespace {
constexpr double worst_fraction = 0.01;

double nearest_rank(const std::vector<double>& sorted, double fraction) {
    auto rank = static_cast<std::size_t>(std::ceil(fraction * static_cast<double>(sorted.size())));
    return sorted[std::clamp<std::size_t>(rank, 1, sorted.size()) - 1];
}

double worst_fraction_fps(const std::vector<double>& sorted) {
    auto count = std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(worst_fraction * static_cast<double>(sorted.size()))));
    auto worst = std::accumulate(sorted.end() - static_cast<std::ptrdiff_t>(count), sorted.end(), 0.0) / static_cast<double>(count);
    return 1000.0 / worst;
}

std::string number(double value) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.3f", value);
    return text;
}
}

FrameTimeWindow::FrameTimeWindow(std::size_t capacity) : capacity_(capacity) {
    intervals_.reserve(capacity);
}

bool FrameTimeWindow::add(double interval_ms) {
    if (!std::isfinite(interval_ms) || interval_ms <= 0.0) return false;
    intervals_.push_back(interval_ms);
    return intervals_.size() >= capacity_;
}

FrameTimeSummary FrameTimeWindow::summarize() const {
    FrameTimeSummary summary;
    if (intervals_.empty()) return summary;
    std::vector<double> sorted = intervals_;
    std::sort(sorted.begin(), sorted.end());
    summary.frames = sorted.size();
    summary.mean_ms = std::accumulate(sorted.begin(), sorted.end(), 0.0) / static_cast<double>(sorted.size());
    summary.fps = 1000.0 / summary.mean_ms;
    summary.p50_ms = nearest_rank(sorted, 0.50);
    summary.p95_ms = nearest_rank(sorted, 0.95);
    summary.p99_ms = nearest_rank(sorted, 0.99);
    summary.max_ms = sorted.back();
    summary.low1_fps = worst_fraction_fps(sorted);
    return summary;
}

void FrameTimeWindow::clear() noexcept {
    intervals_.clear();
}

std::string frame_time_line(const FrameTimeSummary& summary) {
    return "frames=" + std::to_string(summary.frames) + " fps=" + number(summary.fps) + " mean_ms=" + number(summary.mean_ms) +
        " p50_ms=" + number(summary.p50_ms) + " p95_ms=" + number(summary.p95_ms) + " p99_ms=" + number(summary.p99_ms) +
        " max_ms=" + number(summary.max_ms) + " low1_fps=" + number(summary.low1_fps);
}
}
