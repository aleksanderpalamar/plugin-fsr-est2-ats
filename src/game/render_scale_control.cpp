#include "game/render_scale_control.hpp"

#include <cstdio>

namespace neuralfx::game {
namespace {
constexpr std::uint32_t size_tolerance_px = 2;

bool near(std::uint32_t left, std::uint32_t right) noexcept {
    return (left > right ? left - right : right - left) <= size_tolerance_px;
}

std::uint32_t scaled(std::uint32_t size, float scale) noexcept {
    return static_cast<std::uint32_t>(static_cast<float>(size) * scale);
}

std::string size_text(std::uint32_t width, std::uint32_t height) {
    return std::to_string(width) + "x" + std::to_string(height);
}

std::string scale_text(ScaleValues values) {
    char text[48];
    std::snprintf(text, sizeof(text), "%.4f,%.4f", static_cast<double>(values.x), static_cast<double>(values.y));
    return text;
}
}

bool RenderScaleControl::at_target(temporal::RenderSize render, temporal::RenderSize output) const noexcept {
    return near(render.width, scaled(output.width, target_.x)) && near(render.height, scaled(output.height, target_.y));
}

std::optional<std::string> RenderScaleControl::observe(temporal::RenderSize render, temporal::RenderSize output) {
    if (render.width == 0 || render.height == 0 || output.width == 0 || output.height == 0) return std::nullopt;
    if (state_ == ScaleState::Waiting) return start(render, output);
    if (state_ == ScaleState::Trying) return verify(render, output);
    return std::nullopt;
}

std::optional<std::string> RenderScaleControl::start(temporal::RenderSize render, temporal::RenderSize output) {
    if (at_target(render, output)) {
        state_ = ScaleState::Applied;
        return "render scale already " + size_text(render.width, render.height);
    }
    ScaleValues current{static_cast<float>(render.width) / static_cast<float>(output.width),
        static_cast<float>(render.height) / static_cast<float>(output.height)};
    candidates_ = variables_.locate(current);
    if (candidates_ == 0) {
        state_ = ScaleState::Unavailable;
        return "render scale unavailable: the game's r_scale_x/r_scale_y values " + scale_text(current) + " were not found";
    }
    return try_candidate();
}

std::optional<std::string> RenderScaleControl::try_candidate() {
    while (candidate_ < candidates_) {
        auto values = variables_.read(candidate_);
        if (values && variables_.write(candidate_, target_)) {
            original_ = values;
            frames_ = 0;
            state_ = ScaleState::Trying;
            return "render scale trying slot " + std::to_string(candidate_) + " of " + std::to_string(candidates_) +
                ": " + scale_text(*values) + " -> " + scale_text(target_);
        }
        ++candidate_;
    }
    original_.reset();
    state_ = ScaleState::Unavailable;
    return "render scale unavailable: the game did not change its render size after the r_scale values were set";
}

std::optional<std::string> RenderScaleControl::verify(temporal::RenderSize render, temporal::RenderSize output) {
    if (at_target(render, output)) {
        state_ = ScaleState::Applied;
        return "render scale applied: render " + size_text(render.width, render.height) + " for output " +
            size_text(output.width, output.height) + " after " + std::to_string(frames_) + " frames";
    }
    if (++frames_ < verify_frames_) return std::nullopt;
    if (original_) variables_.write(candidate_, *original_);
    ++candidate_;
    return try_candidate();
}
}
