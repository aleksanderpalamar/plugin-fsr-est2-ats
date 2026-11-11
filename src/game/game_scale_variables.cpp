#include "game/game_scale_variables.hpp"

#include <algorithm>

namespace neuralfx::game {
namespace {
constexpr std::size_t object_window = 0x200;
constexpr std::size_t first_value_offset = 0x20;
constexpr std::size_t largest_candidate_count = 6;
constexpr float value_tolerance = 0.002f;

std::vector<std::span<std::byte>> writable_sections(HMODULE module) {
    std::vector<std::span<std::byte>> sections;
    auto base = reinterpret_cast<std::byte*>(module);
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (!module || dos->e_magic != IMAGE_DOS_SIGNATURE) return sections;
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return sections;
    auto section = IMAGE_FIRST_SECTION(nt);
    for (WORD index = 0; index < nt->FileHeader.NumberOfSections; ++index, ++section)
        if (section->Characteristics & IMAGE_SCN_MEM_WRITE)
            sections.emplace_back(base + section->VirtualAddress, section->Misc.VirtualSize);
    return sections;
}

std::span<std::byte> object_in(std::span<std::byte> section, std::string_view name) {
    auto found = find_variable_names(section, name);
    if (found.empty()) return {};
    auto offset = found.front();
    return section.subspan(offset, std::min(object_window, section.size() - offset));
}
}

bool GameScaleVariables::find_objects() {
    for (auto section : writable_sections(module_)) {
        if (x_.empty()) x_ = object_in(section, "r_scale_x");
        if (y_.empty()) y_ = object_in(section, "r_scale_y");
    }
    return !x_.empty() && !y_.empty();
}

std::size_t GameScaleVariables::locate(ScaleValues current) {
    slots_.clear();
    if (!find_objects()) return 0;
    slots_ = common_value_slots(x_, y_, current, value_tolerance, first_value_offset);
    if (slots_.size() > largest_candidate_count) slots_.resize(largest_candidate_count);
    return slots_.size();
}

std::optional<ValueSlot> GameScaleVariables::slot_at(std::size_t candidate) const noexcept {
    if (candidate >= slots_.size()) return std::nullopt;
    return slots_[candidate];
}

std::optional<ScaleValues> GameScaleVariables::read_slot(ValueSlot slot) const noexcept {
    auto x = read_value(x_, slot);
    auto y = read_value(y_, slot);
    if (!x || !y) return std::nullopt;
    return ScaleValues{*x, *y};
}

bool GameScaleVariables::write_slot(ValueSlot slot, ScaleValues values) noexcept {
    return write_value(x_, slot, values.x) && write_value(y_, slot, values.y);
}

std::optional<ScaleValues> GameScaleVariables::read(std::size_t candidate) {
    auto slot = slot_at(candidate);
    return slot ? read_slot(*slot) : std::nullopt;
}

bool GameScaleVariables::write(std::size_t candidate, ScaleValues values) {
    auto slot = slot_at(candidate);
    return slot && write_slot(*slot, values);
}

std::vector<std::string> GameScaleVariables::describe() const {
    std::vector<std::string> lines;
    for (auto [name, object] : {std::pair{"r_scale_x", x_}, std::pair{"r_scale_y", y_}})
        for (auto& row : hex_rows(object, 32)) lines.push_back(std::string(name) + " " + row);
    for (const auto& slot : slots_)
        lines.push_back("candidate offset=" + std::to_string(slot.offset) +
            (slot.kind == ValueKind::Float64 ? " double" : " float"));
    return lines;
}
}
