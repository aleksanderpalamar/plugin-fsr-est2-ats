#include "renderer/history_motion.hpp"

using neuralfx::HistoryMotion;
using neuralfx::TestMode;
using neuralfx::choose_history_motion;
using neuralfx::needs_scene_capture;
using neuralfx::temporal::RenderSize;

int main() {
    constexpr RenderSize output{1920, 1080};
    if (choose_history_motion(true, output) != HistoryMotion::Engine) return 1;
    if (choose_history_motion(true, std::nullopt) != HistoryMotion::Engine) return 2;
    if (choose_history_motion(false, output) != HistoryMotion::Camera) return 3;
    if (choose_history_motion(false, std::nullopt) != HistoryMotion::None) return 4;
    if (choose_history_motion(false, RenderSize{2560, 1440}) != HistoryMotion::Camera) return 5;
    if (choose_history_motion(false, RenderSize{1280, 720}) != HistoryMotion::Camera) return 6;
    if (!needs_scene_capture(TestMode::Raytracing, false)) return 7;
    if (!needs_scene_capture(TestMode::Photoreal, false)) return 8;
    if (needs_scene_capture(TestMode::Raytracing, true)) return 9;
    if (needs_scene_capture(TestMode::Copy, false)) return 10;
    if (needs_scene_capture(TestMode::Hook, false)) return 11;
    return 0;
}
