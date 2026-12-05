#include "game/render_scale_control.hpp"

#include <iostream>
#include <vector>

using namespace neuralfx::game;
using neuralfx::temporal::RenderSize;

namespace {
constexpr RenderSize output{1920, 1080};

struct FakeVariables final : ScaleVariables {
    std::vector<ScaleValues> slots;
    std::size_t live = 0;
    bool locate_called = false;
    ScaleValues located_with{};

    std::size_t locate(ScaleValues current) override {
        locate_called = true;
        located_with = current;
        return slots.size();
    }
    std::optional<ScaleValues> read(std::size_t candidate) override {
        if (candidate >= slots.size()) return std::nullopt;
        return slots[candidate];
    }
    bool write(std::size_t candidate, ScaleValues values) override {
        if (candidate >= slots.size()) return false;
        slots[candidate] = values;
        return true;
    }
    RenderSize render() const {
        auto values = slots.empty() ? ScaleValues{0.75f, 1.0f} : slots[live];
        return {static_cast<std::uint32_t>(output.width * values.x), static_cast<std::uint32_t>(output.height * values.y)};
    }
};

ScaleValues quality() {
    return {1.0f / 1.5f, 1.0f / 1.5f};
}

int run(RenderScaleControl& control, FakeVariables& variables, int frames) {
    for (int frame = 0; frame < frames; ++frame) control.observe(variables.render(), output);
    return 0;
}

int applies_through_the_live_slot() {
    FakeVariables variables;
    variables.slots = {{0.75f, 1.0f}, {0.75f, 1.0f}};
    variables.live = 1;
    RenderScaleControl control(variables, quality(), 10);
    run(control, variables, 40);
    if (control.state() != ScaleState::Applied) return 10;
    if (variables.located_with.x != 0.75f || variables.located_with.y != 1.0f) return 11;
    if (variables.slots[0].x != 0.75f) return 12;
    if (variables.slots[1].x != quality().x) return 13;
    auto original = control.original();
    return original && original->x == 0.75f && original->y == 1.0f && control.slot() == 1 ? 0 : 14;
}

int nothing_to_do_when_the_render_matches() {
    FakeVariables variables;
    variables.slots = {quality()};
    RenderScaleControl control(variables, quality(), 10);
    run(control, variables, 3);
    return control.state() == ScaleState::Applied && !variables.locate_called && !control.original() ? 0 : 20;
}

int reverts_when_the_game_ignores_the_value() {
    FakeVariables variables;
    variables.slots = {{0.75f, 1.0f}};
    variables.live = 0;
    RenderScaleControl control(variables, quality(), 10);
    for (int frame = 0; frame < 40; ++frame) control.observe({1440, 1080}, output);
    if (control.state() != ScaleState::Unavailable) return 30;
    return variables.slots[0].x == 0.75f && variables.slots[0].y == 1.0f ? 0 : 31;
}

int no_candidates_is_unavailable() {
    FakeVariables variables;
    RenderScaleControl control(variables, quality(), 10);
    auto message = control.observe({1440, 1080}, output);
    return control.state() == ScaleState::Unavailable && message && !message->empty() ? 0 : 40;
}

int empty_sizes_are_ignored() {
    FakeVariables variables;
    variables.slots = {{0.75f, 1.0f}};
    RenderScaleControl control(variables, quality(), 10);
    control.observe({0, 0}, output);
    control.observe({1440, 1080}, {0, 0});
    return control.state() == ScaleState::Waiting && !variables.locate_called ? 0 : 50;
}

int messages_report_each_step() {
    FakeVariables variables;
    variables.slots = {{0.75f, 1.0f}};
    RenderScaleControl control(variables, quality(), 10);
    auto first = control.observe(variables.render(), output);
    if (!first || first->find("trying") == std::string::npos) return 60;
    std::optional<std::string> applied;
    for (int frame = 0; frame < 5 && !applied; ++frame) applied = control.observe(variables.render(), output);
    return applied && applied->find("1280x720") != std::string::npos ? 0 : 61;
}
}

int main() {
    for (auto test_case : {applies_through_the_live_slot, nothing_to_do_when_the_render_matches,
             reverts_when_the_game_ignores_the_value, no_candidates_is_unavailable, empty_sizes_are_ignored,
             messages_report_each_step}) {
        if (int code = test_case(); code != 0) {
            std::cerr << "render_scale_control case failed: " << code << '\n';
            return code;
        }
    }
    return 0;
}
