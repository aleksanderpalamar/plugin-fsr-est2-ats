#pragma once

#include "temporal/projection_jitter.hpp"
#include "upscale/upscale_quality.hpp"

#include <string>

namespace neuralfx::upscale {
enum class ProfileFit { NotApplicable, Matches, Differs };

float scale_ratio(QualityProfile profile) noexcept;
const char* profile_name(QualityProfile profile) noexcept;
temporal::RenderSize render_size_for(QualityProfile profile, temporal::RenderSize output) noexcept;
ProfileFit fit_of(QualityProfile profile, temporal::RenderSize render, temporal::RenderSize output) noexcept;
std::string profile_advice(QualityProfile profile, temporal::RenderSize render, temporal::RenderSize output);
}
