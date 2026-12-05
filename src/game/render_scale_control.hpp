#pragma once

#include "game/cvar_scan.hpp"
#include "temporal/projection_jitter.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace neuralfx::game {
class ScaleVariables {
public:
    virtual ~ScaleVariables() = default;
    virtual std::size_t locate(ScaleValues current) = 0;
    virtual std::optional<ScaleValues> read(std::size_t candidate) = 0;
    virtual bool write(std::size_t candidate, ScaleValues values) = 0;
};

enum class ScaleState { Waiting, Trying, Applied, Unavailable };

class RenderScaleControl {
public:
    RenderScaleControl(ScaleVariables& variables, ScaleValues target, int verify_frames) noexcept
        : variables_(variables), target_(target), verify_frames_(verify_frames) {}
    std::optional<std::string> observe(temporal::RenderSize render, temporal::RenderSize output);
    ScaleState state() const noexcept { return state_; }
    std::optional<ScaleValues> original() const noexcept { return original_; }
    std::size_t slot() const noexcept { return candidate_; }

private:
    std::optional<std::string> start(temporal::RenderSize render, temporal::RenderSize output);
    std::optional<std::string> try_candidate();
    std::optional<std::string> verify(temporal::RenderSize render, temporal::RenderSize output);
    bool at_target(temporal::RenderSize render, temporal::RenderSize output) const noexcept;

    ScaleVariables& variables_;
    ScaleValues target_;
    int verify_frames_;
    ScaleState state_ = ScaleState::Waiting;
    std::optional<ScaleValues> original_;
    std::size_t candidates_ = 0;
    std::size_t candidate_ = 0;
    int frames_ = 0;
};
}
