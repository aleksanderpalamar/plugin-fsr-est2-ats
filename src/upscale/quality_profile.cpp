#include "upscale/quality_profile.hpp"

#include <cstdio>
#include <cstdlib>

namespace neuralfx::upscale {
namespace {
constexpr std::uint32_t size_tolerance_px = 2;

bool near(std::uint32_t left, std::uint32_t right) noexcept {
    std::uint32_t distance = left > right ? left - right : right - left;
    return distance <= size_tolerance_px;
}

std::string dimensions(temporal::RenderSize size) {
    return std::to_string(size.width) + "x" + std::to_string(size.height);
}

std::string scale_text(std::uint32_t render, std::uint32_t output) {
    char text[16];
    std::snprintf(text, sizeof(text), "%.3f", output ? static_cast<double>(render) / output : 1.0);
    return text;
}
}

float scale_ratio(QualityProfile profile) noexcept {
    switch (profile) {
    case QualityProfile::Quality: return 1.5f;
    case QualityProfile::Balanced: return 1.7f;
    case QualityProfile::Performance: return 2.0f;
    case QualityProfile::UltraPerformance: return 3.0f;
    case QualityProfile::Custom: break;
    }
    return 1.0f;
}

const char* profile_name(QualityProfile profile) noexcept {
    switch (profile) {
    case QualityProfile::Quality: return "quality";
    case QualityProfile::Balanced: return "balanced";
    case QualityProfile::Performance: return "performance";
    case QualityProfile::UltraPerformance: return "ultra_performance";
    case QualityProfile::Custom: break;
    }
    return "custom";
}

temporal::RenderSize render_size_for(QualityProfile profile, temporal::RenderSize output) noexcept {
    float ratio = scale_ratio(profile);
    return {static_cast<std::uint32_t>(output.width / ratio), static_cast<std::uint32_t>(output.height / ratio)};
}

ProfileFit fit_of(QualityProfile profile, temporal::RenderSize render, temporal::RenderSize output) noexcept {
    if (profile == QualityProfile::Custom) return ProfileFit::NotApplicable;
    auto expected = render_size_for(profile, output);
    bool matches = near(render.width, expected.width) && near(render.height, expected.height);
    return matches ? ProfileFit::Matches : ProfileFit::Differs;
}

std::string profile_advice(QualityProfile profile, temporal::RenderSize render, temporal::RenderSize output) {
    if (fit_of(profile, render, output) != ProfileFit::Differs) return {};
    auto expected = render_size_for(profile, output);
    return std::string("profile ") + profile_name(profile) + " expects render " + dimensions(expected) +
        " for output " + dimensions(output) + " but the game renders " + dimensions(render) +
        "; set r_scale_x " + scale_text(expected.width, output.width) + " and r_scale_y " +
        scale_text(expected.height, output.height) + " in the game's config";
}
}
