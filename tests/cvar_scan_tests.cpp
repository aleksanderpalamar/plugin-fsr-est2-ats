#include "game/cvar_scan.hpp"

#include <cstring>
#include <iostream>
#include <vector>

using namespace neuralfx::game;

namespace {
constexpr std::size_t object_size = 0x140;

std::vector<std::byte> object(const char* name, float current, float other_value) {
    std::vector<std::byte> memory(object_size);
    std::memcpy(memory.data(), name, std::strlen(name) + 1);
    std::memcpy(memory.data() + 0x20, "1.0", 4);
    std::memcpy(memory.data() + 0x100, &other_value, sizeof(float));
    std::memcpy(memory.data() + 0x118, &current, sizeof(float));
    double wide = current;
    std::memcpy(memory.data() + 0x128, &wide, sizeof(double));
    return memory;
}

int names_are_found_at_object_starts() {
    std::vector<std::byte> memory(0x100);
    std::memcpy(memory.data() + 0x10, "r_scale_x", 10);
    std::memcpy(memory.data() + 0x40, "r_scale_x_extra", 16);
    std::memcpy(memory.data() + 0x61, "r_scale_x", 10);
    std::memcpy(memory.data() + 0x80, "xr_scale_x", 11);
    auto found = find_variable_names(memory, "r_scale_x");
    return found.size() == 1 && found[0] == 0x10 ? 0 : 10;
}

int slots_need_both_axes() {
    auto x = object("r_scale_x", 0.75f, 0.75f);
    auto y = object("r_scale_y", 1.0f, 0.5f);
    auto slots = common_value_slots(x, y, {0.75f, 1.0f}, 0.002f, 0x20);
    if (slots.size() != 2) return 20;
    if (slots[0].offset != 0x118 || slots[0].kind != ValueKind::Float32) return 21;
    return slots[1].offset == 0x128 && slots[1].kind == ValueKind::Float64 ? 0 : 22;
}

int tolerance_accepts_rounded_scales() {
    auto x = object("r_scale_x", 0.667f, 0.0f);
    auto y = object("r_scale_y", 0.667f, 0.0f);
    return common_value_slots(x, y, {1280.0f / 1920.0f, 720.0f / 1080.0f}, 0.002f, 0x20).size() == 2 ? 0 : 30;
}

int values_are_read_and_written() {
    auto memory = object("r_scale_x", 0.75f, 0.0f);
    ValueSlot single{0x118, ValueKind::Float32};
    ValueSlot wide{0x128, ValueKind::Float64};
    if (read_value(memory, single) != 0.75f) return 40;
    if (!write_value(memory, single, 0.5f) || read_value(memory, single) != 0.5f) return 41;
    if (!write_value(memory, wide, 0.25f) || read_value(memory, wide) != 0.25f) return 42;
    return !write_value(memory, {object_size - 2, ValueKind::Float32}, 1.0f) && !read_value(memory, {object_size, ValueKind::Float64}) ? 0 : 43;
}

int hex_dump_lists_rows() {
    std::vector<std::byte> memory(20, std::byte{0xab});
    auto lines = hex_rows(memory, 16);
    return lines.size() == 2 && lines[0].starts_with("0000: ab ab") && lines[1].starts_with("0010: ab ab ab ab") ? 0 : 50;
}
}

int main() {
    for (auto test_case : {names_are_found_at_object_starts, slots_need_both_axes, tolerance_accepts_rounded_scales,
             values_are_read_and_written, hex_dump_lists_rows}) {
        if (int code = test_case(); code != 0) {
            std::cerr << "cvar_scan case failed: " << code << '\n';
            return code;
        }
    }
    return 0;
}
