#include "dxgi/depth_selection.hpp"

namespace neuralfx {
namespace {
std::uint64_t area(DepthCandidate candidate) noexcept {
    return static_cast<std::uint64_t>(candidate.width) * candidate.height;
}
}

void DepthSelector::begin_frame() noexcept {
    if (!remembered_seen_) remembered_.reset();
    remembered_seen_ = false;
    copied_.reset();
}

void DepthSelector::reset() noexcept {
    remembered_.reset();
    remembered_seen_ = false;
    copied_.reset();
}

void DepthSelector::remember_scene() noexcept {
    if (!scene_) return;
    if (auto scene = scene_()) {
        if (remembered_ != scene) remembered_seen_ = false;
        remembered_ = scene;
    }
}

DepthChoice DepthSelector::offer(DepthCandidate candidate) noexcept {
    remember_scene();
    if (!remembered_) return offer_largest(candidate);
    if (candidate.id != *remembered_) return DepthChoice::Skip;
    remembered_seen_ = true;
    copied_ = candidate;
    return DepthChoice::Copy;
}

DepthChoice DepthSelector::offer_largest(DepthCandidate candidate) noexcept {
    if (copied_ && area(candidate) < area(*copied_)) return DepthChoice::Skip;
    copied_ = candidate;
    return DepthChoice::Copy;
}
}
