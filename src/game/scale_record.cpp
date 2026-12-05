#include "game/scale_record.hpp"

#include <cmath>
#include <sstream>

namespace neuralfx::game {
namespace {
constexpr float largest_scale = 4.0f;

bool valid(float value) noexcept {
    return std::isfinite(value) && value > 0.0f && value <= largest_scale;
}
}

std::string format_record(const ScaleRecord& record) {
    std::ostringstream text;
    text << record.original.x << ' ' << record.original.y << ' ' << record.applied.x << ' ' << record.applied.y << ' '
         << record.slot.offset << ' ' << (record.slot.kind == ValueKind::Float64 ? 1 : 0) << '\n';
    return text.str();
}

std::optional<ScaleRecord> parse_record(std::string_view text) {
    std::istringstream input{std::string(text)};
    ScaleRecord record;
    long long offset = -1;
    int kind = -1;
    if (!(input >> record.original.x >> record.original.y >> record.applied.x >> record.applied.y >> offset >> kind))
        return std::nullopt;
    for (float value : {record.original.x, record.original.y, record.applied.x, record.applied.y})
        if (!valid(value)) return std::nullopt;
    if (offset < 0 || (kind != 0 && kind != 1)) return std::nullopt;
    record.slot = {static_cast<std::size_t>(offset), kind == 1 ? ValueKind::Float64 : ValueKind::Float32};
    return record;
}
}
