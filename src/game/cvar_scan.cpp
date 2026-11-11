#include "game/cvar_scan.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace neuralfx::game {
namespace {
constexpr std::size_t object_alignment = 8;

std::size_t width_of(ValueKind kind) noexcept {
    return kind == ValueKind::Float32 ? sizeof(float) : sizeof(double);
}

bool name_at(std::span<const std::byte> memory, std::size_t offset, std::string_view name) noexcept {
    if (offset + name.size() + 1 > memory.size()) return false;
    if (std::memcmp(memory.data() + offset, name.data(), name.size()) != 0) return false;
    return memory[offset + name.size()] == std::byte{0};
}

bool near(std::optional<float> value, float expected, float tolerance) noexcept {
    return value && std::isfinite(*value) && std::fabs(*value - expected) <= tolerance;
}
}

std::vector<std::size_t> find_variable_names(std::span<const std::byte> memory, std::string_view name) {
    std::vector<std::size_t> found;
    for (std::size_t offset = 0; offset + name.size() < memory.size(); offset += object_alignment)
        if (name_at(memory, offset, name)) found.push_back(offset);
    return found;
}

std::vector<ValueSlot> common_value_slots(std::span<const std::byte> x_object, std::span<const std::byte> y_object,
    ScaleValues current, float tolerance, std::size_t first_offset) {
    std::vector<ValueSlot> slots;
    std::size_t size = std::min(x_object.size(), y_object.size());
    for (std::size_t offset = first_offset; offset < size; offset += sizeof(float)) {
        for (auto kind : {ValueKind::Float32, ValueKind::Float64}) {
            ValueSlot slot{offset, kind};
            if (kind == ValueKind::Float64 && offset % sizeof(double) != 0) continue;
            if (near(read_value(x_object, slot), current.x, tolerance) && near(read_value(y_object, slot), current.y, tolerance))
                slots.push_back(slot);
        }
    }
    return slots;
}

std::optional<float> read_value(std::span<const std::byte> object, ValueSlot slot) noexcept {
    if (slot.offset + width_of(slot.kind) > object.size()) return std::nullopt;
    if (slot.kind == ValueKind::Float32) {
        float value = 0.0f;
        std::memcpy(&value, object.data() + slot.offset, sizeof(value));
        return value;
    }
    double value = 0.0;
    std::memcpy(&value, object.data() + slot.offset, sizeof(value));
    return static_cast<float>(value);
}

bool write_value(std::span<std::byte> object, ValueSlot slot, float value) noexcept {
    if (slot.offset + width_of(slot.kind) > object.size()) return false;
    if (slot.kind == ValueKind::Float32) {
        std::memcpy(object.data() + slot.offset, &value, sizeof(value));
        return true;
    }
    double wide = value;
    std::memcpy(object.data() + slot.offset, &wide, sizeof(wide));
    return true;
}

std::vector<std::string> hex_rows(std::span<const std::byte> memory, std::size_t row_bytes) {
    std::vector<std::string> rows;
    for (std::size_t start = 0; start < memory.size(); start += row_bytes) {
        char label[32];
        std::snprintf(label, sizeof(label), "%04zx:", start);
        std::string row = label;
        for (std::size_t index = start; index < std::min(memory.size(), start + row_bytes); ++index) {
            char cell[4];
            std::snprintf(cell, sizeof(cell), " %02x", static_cast<unsigned>(memory[index]));
            row += cell;
        }
        rows.push_back(row);
    }
    return rows;
}
}
