#include "game/render_scale_runtime.hpp"
#include "common/logger.hpp"
#include "game/scale_record.hpp"
#include "upscale/quality_profile.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace neuralfx::game {
namespace {
constexpr int verify_frames = 90;

std::filesystem::path record_path() {
    return module_directory() / L"NeuralFX" / L"render-scale-original.txt";
}

std::optional<ScaleRecord> load_record() {
    std::ifstream file(record_path());
    if (!file) return std::nullopt;
    std::ostringstream text;
    text << file.rdbuf();
    return parse_record(text.str());
}

void save_record(const ScaleRecord& record) {
    std::ofstream file(record_path(), std::ios::trunc);
    file << format_record(record);
}

ScaleValues profile_values(upscale::QualityProfile profile) noexcept {
    float scale = upscale::render_scale(profile);
    return {scale, scale};
}

void log_scale(const std::string& message) noexcept {
    try {
        log("Upscale: " + message);
    } catch (...) {
    }
}
}

RenderScaleRuntime::RenderScaleRuntime(upscale::QualityProfile profile)
    : variables_(GetModuleHandleW(nullptr)), control_(variables_, profile_values(profile), verify_frames) {}

void RenderScaleRuntime::observe(temporal::RenderSize render, temporal::RenderSize output) noexcept {
    try {
        auto before = control_.state();
        auto message = control_.observe(render, output);
        if (message) log_scale(*message);
        if (!described_ && before == ScaleState::Waiting && control_.state() != ScaleState::Applied) {
            described_ = true;
            for (const auto& line : variables_.describe()) log_scale("render scale memory " + line);
        }
        if (before != ScaleState::Applied && control_.state() == ScaleState::Applied) remember();
    } catch (...) {
    }
}

void RenderScaleRuntime::remember() noexcept {
    try {
        auto original = control_.original();
        auto slot = variables_.slot_at(control_.slot());
        auto applied = slot ? variables_.read_slot(*slot) : std::nullopt;
        if (!original || !slot || !applied) return;
        auto record = load_record().value_or(ScaleRecord{*original, *applied, *slot});
        record.applied = *applied;
        record.slot = *slot;
        save_record(record);
    } catch (...) {
    }
}

void restore_original_render_scale() noexcept {
    try {
        auto record = load_record();
        if (!record) return;
        GameScaleVariables variables(GetModuleHandleW(nullptr));
        auto current = variables.find_objects() ? variables.read_slot(record->slot) : std::nullopt;
        bool applied = current && std::fabs(current->x - record->applied.x) < 0.002f && std::fabs(current->y - record->applied.y) < 0.002f;
        if (applied && variables.write_slot(record->slot, record->original))
            log_scale("render scale restored to the game's own values");
        else
            log_scale("render scale not restored: the game's r_scale values changed since the plugin set them");
        std::filesystem::remove(record_path());
    } catch (...) {
    }
}
}
