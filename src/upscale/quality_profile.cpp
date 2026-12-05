#include "upscale/quality_profile.hpp"

namespace neuralfx::upscale {
namespace {
constexpr std::uint32_t size_tolerance_px = 2;

bool near(std::uint32_t left, std::uint32_t right) noexcept {
    std::uint32_t distance = left > right ? left - right : right - left;
    return distance <= size_tolerance_px;
}
}

float scale_ratio(QualityProfile profile) noexcept {
    switch (profile) {
    case QualityProfile::Quality: return 1.5f;
    case QualityProfile::Balanced: return 1.7f;
    case QualityProfile::Performance: return 2.0f;
    case QualityProfile::UltraPerformance: return 3.0f;
    case QualityProfile::Off: break;
    }
    return 1.0f;
}

float render_scale(QualityProfile profile) noexcept {
    return 1.0f / scale_ratio(profile);
}

const char* profile_name(QualityProfile profile) noexcept {
    switch (profile) {
    case QualityProfile::Quality: return "quality";
    case QualityProfile::Balanced: return "balanced";
    case QualityProfile::Performance: return "performance";
    case QualityProfile::UltraPerformance: return "ultra_performance";
    case QualityProfile::Off: break;
    }
    return "off";
}

temporal::RenderSize render_size_for(QualityProfile profile, temporal::RenderSize output) noexcept {
    float ratio = scale_ratio(profile);
    return {static_cast<std::uint32_t>(output.width / ratio), static_cast<std::uint32_t>(output.height / ratio)};
}

ProfileFit fit_of(QualityProfile profile, temporal::RenderSize render, temporal::RenderSize output) noexcept {
    if (profile == QualityProfile::Off) return ProfileFit::NotApplicable;
    auto expected = render_size_for(profile, output);
    bool matches = near(render.width, expected.width) && near(render.height, expected.height);
    return matches ? ProfileFit::Matches : ProfileFit::Differs;
}

std::optional<UpscaleMode> requested_mode(UpscaleMode mode, QualityProfile profile) noexcept {
    if (profile == QualityProfile::Off || mode == UpscaleMode::Off) return std::nullopt;
    return mode;
}
}
