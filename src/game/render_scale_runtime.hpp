#pragma once

#include "game/game_scale_variables.hpp"
#include "upscale/upscale_quality.hpp"

namespace neuralfx::game {
class RenderScaleRuntime {
public:
    explicit RenderScaleRuntime(upscale::QualityProfile profile);
    void observe(temporal::RenderSize render, temporal::RenderSize output) noexcept;

private:
    void remember() noexcept;

    GameScaleVariables variables_;
    RenderScaleControl control_;
    bool described_ = false;
};

void restore_original_render_scale() noexcept;
}
