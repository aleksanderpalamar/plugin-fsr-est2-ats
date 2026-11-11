#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace neuralfx::game {
enum class ValueKind { Float32, Float64 };

struct ValueSlot {
    std::size_t offset = 0;
    ValueKind kind = ValueKind::Float32;
};

struct ScaleValues {
    float x = 1.0f;
    float y = 1.0f;
};

std::vector<std::size_t> find_variable_names(std::span<const std::byte> memory, std::string_view name);
std::vector<ValueSlot> common_value_slots(std::span<const std::byte> x_object, std::span<const std::byte> y_object,
    ScaleValues current, float tolerance, std::size_t first_offset);
std::optional<float> read_value(std::span<const std::byte> object, ValueSlot slot) noexcept;
bool write_value(std::span<std::byte> object, ValueSlot slot, float value) noexcept;
std::vector<std::string> hex_rows(std::span<const std::byte> memory, std::size_t row_bytes);
}
