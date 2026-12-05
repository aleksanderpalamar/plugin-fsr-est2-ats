#include "common/logger.hpp"
#include "game/game_scale_variables.hpp"
#include "game/render_scale_runtime.hpp"
#include "game/scale_record.hpp"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace neuralfx::game;

namespace {
constexpr std::size_t object_size = 0x140;
constexpr std::size_t value_offset = 0x118;

alignas(16) std::byte x_object[object_size];
alignas(16) std::byte y_object[object_size];

void fill(std::byte* object, const char* name, float value) {
    std::memset(object, 0, object_size);
    std::memcpy(object, name, std::strlen(name) + 1);
    std::memcpy(object + value_offset, &value, sizeof(value));
}

float value_of(const std::byte* object) {
    float value = 0.0f;
    std::memcpy(&value, object + value_offset, sizeof(value));
    return value;
}

int locates_and_writes_the_module_variables() {
    fill(x_object, "r_scale_x", 0.75f);
    fill(y_object, "r_scale_y", 1.0f);
    GameScaleVariables variables(GetModuleHandleW(nullptr));
    if (variables.locate({0.75f, 1.0f}) != 1) return 10;
    if (variables.slot_at(0)->offset != value_offset) return 11;
    if (!variables.write(0, {0.5f, 0.5f})) return 12;
    if (value_of(x_object) != 0.5f || value_of(y_object) != 0.5f) return 13;
    return variables.describe().size() > 2 ? 0 : 14;
}

int restores_the_recorded_values() {
    fill(x_object, "r_scale_x", 0.5f);
    fill(y_object, "r_scale_y", 0.5f);
    auto path = neuralfx::module_directory() / L"NeuralFX" / L"render-scale-original.txt";
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path) << format_record({{0.75f, 1.0f}, {0.5f, 0.5f}, {value_offset, ValueKind::Float32}});
    restore_original_render_scale();
    if (value_of(x_object) != 0.75f || value_of(y_object) != 1.0f) return 20;
    return std::filesystem::exists(path) ? 21 : 0;
}

int leaves_changed_values_alone() {
    fill(x_object, "r_scale_x", 0.9f);
    fill(y_object, "r_scale_y", 0.9f);
    auto path = neuralfx::module_directory() / L"NeuralFX" / L"render-scale-original.txt";
    std::ofstream(path) << format_record({{0.75f, 1.0f}, {0.5f, 0.5f}, {value_offset, ValueKind::Float32}});
    restore_original_render_scale();
    if (value_of(x_object) != 0.9f) return 30;
    return std::filesystem::exists(path) ? 31 : 0;
}
}

int main() {
    for (auto test_case : {locates_and_writes_the_module_variables, restores_the_recorded_values, leaves_changed_values_alone}) {
        if (int code = test_case(); code != 0) {
            std::cerr << "game_scale_variables case failed: " << code << '\n';
            return code;
        }
    }
    return 0;
}
