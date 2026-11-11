#include "upscale/quality_profile.hpp"

#include <cmath>
#include <iostream>
#include <string>

using namespace neuralfx::upscale;
using neuralfx::temporal::RenderSize;

namespace {
constexpr RenderSize full_hd{1920, 1080};

bool is(RenderSize size, std::uint32_t width, std::uint32_t height) {
    return size.width == width && size.height == height;
}

int sizes_follow_the_amd_ratios() {
    if (!is(render_size_for(QualityProfile::Quality, full_hd), 1280, 720)) return 10;
    if (!is(render_size_for(QualityProfile::Balanced, full_hd), 1129, 635)) return 11;
    if (!is(render_size_for(QualityProfile::Performance, full_hd), 960, 540)) return 12;
    if (!is(render_size_for(QualityProfile::UltraPerformance, full_hd), 640, 360)) return 13;
    return is(render_size_for(QualityProfile::Off, full_hd), 1920, 1080) ? 0 : 14;
}

int scales_are_the_inverse_ratios() {
    if (std::fabs(render_scale(QualityProfile::Quality) - 1.0f / 1.5f) > 1e-6f) return 15;
    if (std::fabs(render_scale(QualityProfile::UltraPerformance) - 1.0f / 3.0f) > 1e-6f) return 16;
    return render_scale(QualityProfile::Off) == 1.0f ? 0 : 17;
}

int matching_render_fits() {
    if (fit_of(QualityProfile::Quality, {1280, 720}, full_hd) != ProfileFit::Matches) return 20;
    return fit_of(QualityProfile::Quality, {1281, 719}, full_hd) == ProfileFit::Matches ? 0 : 21;
}

int off_has_no_fit() {
    return fit_of(QualityProfile::Off, {1440, 1080}, full_hd) == ProfileFit::NotApplicable ? 0 : 30;
}

int different_render_differs() {
    if (fit_of(QualityProfile::Quality, {1440, 1080}, full_hd) != ProfileFit::Differs) return 40;
    return fit_of(QualityProfile::Quality, {1283, 720}, full_hd) == ProfileFit::Differs ? 0 : 41;
}

int profile_turns_upscaling_on() {
    if (requested_mode(UpscaleMode::Auto, QualityProfile::Off)) return 60;
    if (requested_mode(UpscaleMode::Off, QualityProfile::Quality)) return 61;
    if (requested_mode(UpscaleMode::Auto, QualityProfile::Performance) != UpscaleMode::Auto) return 62;
    return requested_mode(UpscaleMode::Strict, QualityProfile::Balanced) == UpscaleMode::Strict ? 0 : 63;
}

int names_round_trip() {
    if (std::string(profile_name(QualityProfile::Off)) != "off") return 51;
    return std::string(profile_name(QualityProfile::UltraPerformance)) == "ultra_performance" ? 0 : 52;
}
}

int main() {
    for (auto test_case : {sizes_follow_the_amd_ratios, scales_are_the_inverse_ratios, matching_render_fits, off_has_no_fit,
             different_render_differs, profile_turns_upscaling_on, names_round_trip}) {
        if (int code = test_case(); code != 0) {
            std::cerr << "quality_profile case failed: " << code << '\n';
            return code;
        }
    }
    return 0;
}
