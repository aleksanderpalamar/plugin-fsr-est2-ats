#include "performance/cost_stats.hpp"
#include "performance/frame_time_stats.hpp"

#include <cmath>
#include <iostream>
#include <limits>

using namespace neuralfx::performance;

namespace {
bool close(double left, double right) {
    return std::fabs(left - right) < 1e-6;
}

int steady_frames_with_one_spike() {
    FrameTimeWindow window(100);
    for (int frame = 0; frame < 99; ++frame)
        if (window.add(10.0)) return 10;
    if (!window.add(50.0)) return 11;
    auto summary = window.summarize();
    if (summary.frames != 100) return 12;
    if (!close(summary.mean_ms, 10.4) || !close(summary.fps, 1000.0 / 10.4)) return 13;
    if (!close(summary.p50_ms, 10.0) || !close(summary.p95_ms, 10.0) || !close(summary.p99_ms, 10.0)) return 14;
    if (!close(summary.max_ms, 50.0)) return 15;
    return close(summary.low1_fps, 20.0) ? 0 : 16;
}

int tail_percentiles() {
    FrameTimeWindow window(200);
    for (int frame = 0; frame < 190; ++frame) window.add(10.0);
    for (int frame = 0; frame < 10; ++frame) window.add(40.0);
    auto summary = window.summarize();
    if (!close(summary.p95_ms, 10.0) || !close(summary.p99_ms, 40.0)) return 20;
    return close(summary.low1_fps, 25.0) ? 0 : 21;
}

int invalid_intervals_are_ignored() {
    FrameTimeWindow window(2);
    window.add(std::numeric_limits<double>::quiet_NaN());
    window.add(-1.0);
    window.add(0.0);
    if (window.summarize().frames != 0) return 30;
    window.add(8.0);
    if (!window.add(12.0)) return 31;
    return window.summarize().frames == 2 ? 0 : 32;
}

int clearing_starts_a_new_window() {
    FrameTimeWindow window(2);
    window.add(5.0);
    window.add(5.0);
    window.clear();
    return window.summarize().frames == 0 && !window.add(5.0) ? 0 : 40;
}

int empty_window_has_zero_summary() {
    FrameTimeWindow window(4);
    auto summary = window.summarize();
    return summary.frames == 0 && summary.fps == 0.0 && summary.low1_fps == 0.0 ? 0 : 50;
}

int cost_mean_and_max() {
    CostStats cost;
    if (cost.count() != 0 || cost.mean_ms() != 0.0) return 60;
    cost.add(2.0);
    cost.add(6.0);
    cost.add(std::numeric_limits<double>::infinity());
    if (cost.count() != 2 || !close(cost.mean_ms(), 4.0) || !close(cost.max_ms(), 6.0)) return 61;
    cost.clear();
    return cost.count() == 0 && cost.max_ms() == 0.0 ? 0 : 62;
}

int lines_name_every_field() {
    FrameTimeWindow window(2);
    window.add(10.0);
    window.add(20.0);
    auto line = frame_time_line(window.summarize());
    for (const char* part : {"frames=2", "fps=", "p50_ms=", "p95_ms=", "p99_ms=", "max_ms=", "low1_fps="})
        if (line.find(part) == std::string::npos) return 70;
    CostStats cost;
    cost.add(3.0);
    auto text = cost_line("fsr", cost);
    for (const char* part : {"fsr", "frames=1", "mean_ms=3.", "max_ms=3."})
        if (text.find(part) == std::string::npos) return 71;
    return 0;
}
}

int main() {
    for (auto test_case : {steady_frames_with_one_spike, tail_percentiles, invalid_intervals_are_ignored,
             clearing_starts_a_new_window, empty_window_has_zero_summary, cost_mean_and_max, lines_name_every_field}) {
        if (int code = test_case(); code != 0) {
            std::cerr << "frame_time_stats case failed: " << code << '\n';
            return code;
        }
    }
    return 0;
}
