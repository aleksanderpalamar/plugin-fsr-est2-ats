#include "game/scale_record.hpp"

#include <iostream>

using namespace neuralfx::game;

namespace {
int round_trip() {
    ScaleRecord record{{0.75f, 1.0f}, {0.5f, 0.5f}, {0x118, ValueKind::Float64}};
    auto parsed = parse_record(format_record(record));
    if (!parsed) return 10;
    if (parsed->original.x != 0.75f || parsed->original.y != 1.0f) return 11;
    if (parsed->applied.x != 0.5f || parsed->applied.y != 0.5f) return 12;
    return parsed->slot.offset == 0x118 && parsed->slot.kind == ValueKind::Float64 ? 0 : 13;
}

int broken_text_is_rejected() {
    for (const char* text : {"", "0.75 1 0.5", "a b c d e f", "0.75 1 0.5 0.5 280 7", "0.75 1 0.5 0.5 -4 0", "nan 1 0.5 0.5 280 0"})
        if (parse_record(text)) return 20;
    return 0;
}
}

int main() {
    for (auto test_case : {round_trip, broken_text_is_rejected}) {
        if (int code = test_case(); code != 0) {
            std::cerr << "scale_record case failed: " << code << '\n';
            return code;
        }
    }
    return 0;
}
