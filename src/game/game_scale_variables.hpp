#pragma once

#include "game/render_scale_control.hpp"

#include <windows.h>

#include <span>
#include <string>
#include <vector>

namespace neuralfx::game {
class GameScaleVariables final : public ScaleVariables {
public:
    explicit GameScaleVariables(HMODULE module) noexcept : module_(module) {}
    bool find_objects();
    std::size_t locate(ScaleValues current) override;
    std::optional<ScaleValues> read(std::size_t candidate) override;
    bool write(std::size_t candidate, ScaleValues values) override;
    std::optional<ScaleValues> read_slot(ValueSlot slot) const noexcept;
    bool write_slot(ValueSlot slot, ScaleValues values) noexcept;
    std::optional<ValueSlot> slot_at(std::size_t candidate) const noexcept;
    std::vector<std::string> describe() const;

private:
    HMODULE module_;
    std::span<std::byte> x_;
    std::span<std::byte> y_;
    std::vector<ValueSlot> slots_;
};
}
