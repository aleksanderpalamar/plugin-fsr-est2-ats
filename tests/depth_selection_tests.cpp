#include "dxgi/depth_selection.hpp"

#include <iostream>
#include <optional>
#include <string>

namespace {
using neuralfx::DepthCandidate;
using neuralfx::DepthChoice;
using neuralfx::DepthSelector;

constexpr DepthCandidate world{0xA0, 2560, 1440};
constexpr DepthCandidate puddles{0xB0, 1920, 1080};
constexpr DepthCandidate world_native{0xC0, 1920, 1080};
constexpr std::uint64_t upscaled_world = 0xD0;
constexpr DepthCandidate full_size_pass{0xE0, 1920, 1080};

int failures = 0;

void require(bool condition, const std::string& message) {
    if (condition) return;
    std::cerr << message << '\n';
    ++failures;
}

DepthCandidate copied_after(DepthSelector& selector, std::initializer_list<DepthCandidate> sequence) {
    selector.begin_frame();
    DepthCandidate last{};
    for (auto candidate : sequence)
        if (selector.offer(candidate) == DepthChoice::Copy) last = candidate;
    return last;
}

void rain_sequence_keeps_the_world_depth() {
    std::optional<std::uint64_t> scene;
    DepthSelector selector([&] { return scene; });
    for (int frame = 0; frame < 6; ++frame) {
        scene = std::nullopt;
        auto first = frame % 2 == 0 ? puddles : world;
        auto second = frame % 2 == 0 ? world : puddles;
        if (frame > 0) scene = world.id;
        require(copied_after(selector, {first, second}).id == world.id,
            "rain frame " + std::to_string(frame) + " copies the world depth last");
    }
}

void remembered_world_depth_skips_earlier_targets() {
    std::optional<std::uint64_t> scene = world.id;
    DepthSelector selector([&] { return scene; });
    copied_after(selector, {world});
    scene = std::nullopt;
    selector.begin_frame();
    require(selector.offer(puddles) == DepthChoice::Skip, "puddle depth before the geometry pass is skipped");
    require(selector.offer(world) == DepthChoice::Copy, "world depth is copied");
}

void same_size_targets_follow_the_scene() {
    std::optional<std::uint64_t> scene = world_native.id;
    DepthSelector selector([&] { return scene; });
    require(copied_after(selector, {world_native, puddles}).id == world_native.id,
        "at native scale the puddle depth does not replace the world depth");
}

void without_scene_the_largest_target_wins() {
    DepthSelector selector([] { return std::optional<std::uint64_t>{}; });
    require(copied_after(selector, {world, puddles}).id == world.id, "smaller depth does not replace a larger one");
    require(copied_after(selector, {puddles}).id == puddles.id, "menu depth alone is still copied");
}

void scene_depth_outside_capture_falls_back() {
    DepthSelector selector([] { return std::optional<std::uint64_t>(upscaled_world); });
    for (int frame = 0; frame < 3; ++frame)
        require(copied_after(selector, {full_size_pass}).id == full_size_pass.id,
            "frame " + std::to_string(frame) + " copies a full-size depth when the scene depth never reaches capture");
}

void lost_scene_target_falls_back() {
    std::optional<std::uint64_t> scene = world.id;
    DepthSelector selector([&] { return scene; });
    copied_after(selector, {world});
    scene = std::nullopt;
    for (int frame = 0; frame < 3; ++frame) copied_after(selector, {puddles});
    require(copied_after(selector, {puddles}).id == puddles.id, "menu depth is used once the world depth is gone");
}
}

int main() {
    rain_sequence_keeps_the_world_depth();
    remembered_world_depth_skips_earlier_targets();
    same_size_targets_follow_the_scene();
    without_scene_the_largest_target_wins();
    lost_scene_target_falls_back();
    scene_depth_outside_capture_falls_back();
    return failures == 0 ? 0 : 1;
}
