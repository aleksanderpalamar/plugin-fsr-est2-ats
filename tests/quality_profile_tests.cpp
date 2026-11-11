#include "upscale/quality_profile.hpp"

#include <iostream>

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
    return is(render_size_for(QualityProfile::Custom, full_hd), 1920, 1080) ? 0 : 14;
}

int matching_render_needs_no_advice() {
    if (fit_of(QualityProfile::Quality, {1280, 720}, full_hd) != ProfileFit::Matches) return 20;
    if (fit_of(QualityProfile::Quality, {1281, 719}, full_hd) != ProfileFit::Matches) return 21;
    return profile_advice(QualityProfile::Quality, {1280, 720}, full_hd).empty() ? 0 : 22;
}

int custom_never_gives_advice() {
    if (fit_of(QualityProfile::Custom, {1440, 1080}, full_hd) != ProfileFit::NotApplicable) return 30;
    return profile_advice(QualityProfile::Custom, {1440, 1080}, full_hd).empty() ? 0 : 31;
}

int different_render_is_reported() {
    if (fit_of(QualityProfile::Quality, {1440, 1080}, full_hd) != ProfileFit::Differs) return 40;
    if (fit_of(QualityProfile::Quality, {1283, 720}, full_hd) != ProfileFit::Differs) return 41;
    auto advice = profile_advice(QualityProfile::Quality, {1440, 1080}, full_hd);
    for (const char* part : {"quality", "1280x720", "r_scale_x 0.667", "r_scale_y 0.667", "1440x1080"})
        if (advice.find(part) == std::string::npos) return 42;
    return 0;
}

int names_round_trip() {
    for (auto profile : {QualityProfile::Custom, QualityProfile::Quality, QualityProfile::Balanced,
             QualityProfile::Performance, QualityProfile::UltraPerformance})
        if (profile_name(profile) == nullptr) return 50;
    return std::string(profile_name(QualityProfile::UltraPerformance)) == "ultra_performance" ? 0 : 51;
}
}

int main() {
    for (auto test_case : {sizes_follow_the_amd_ratios, matching_render_needs_no_advice, custom_never_gives_advice,
             different_render_is_reported, names_round_trip}) {
        if (int code = test_case(); code != 0) {
            std::cerr << "quality_profile case failed: " << code << '\n';
            return code;
        }
    }
    return 0;
}
