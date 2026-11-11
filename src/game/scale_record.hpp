#pragma once

#include "game/cvar_scan.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace neuralfx::game {
struct ScaleRecord {
    ScaleValues original;
    ScaleValues applied;
    ValueSlot slot;
};

std::string format_record(const ScaleRecord& record);
std::optional<ScaleRecord> parse_record(std::string_view text);
}
