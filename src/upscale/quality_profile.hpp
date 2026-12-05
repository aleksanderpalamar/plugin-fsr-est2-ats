#pragma once

#include "temporal/projection_jitter.hpp"
#include "upscale/upscale_mode.hpp"
#include "upscale/upscale_quality.hpp"

#include <optional>

namespace neuralfx::upscale {
enum class ProfileFit { NotApplicable, Matches, Differs };

float scale_ratio(QualityProfile profile) noexcept;
float render_scale(QualityProfile profile) noexcept;
const char* profile_name(QualityProfile profile) noexcept;
temporal::RenderSize render_size_for(QualityProfile profile, temporal::RenderSize output) noexcept;
ProfileFit fit_of(QualityProfile profile, temporal::RenderSize render, temporal::RenderSize output) noexcept;
std::optional<UpscaleMode> requested_mode(UpscaleMode mode, QualityProfile profile) noexcept;
}
