#include "dxgi/depth_selection.hpp"

namespace neuralfx {
namespace {
std::uint64_t area(DepthCandidate candidate) noexcept {
    return static_cast<std::uint64_t>(candidate.width) * candidate.height;
}
}

void DepthSelector::begin_frame() noexcept {
    remembered_captured_ = remembered_seen_;
    if (!remembered_seen_) remembered_.reset();
    remembered_seen_ = false;
    copied_.reset();
}

void DepthSelector::reset() noexcept {
    remembered_.reset();
    remembered_seen_ = false;
    remembered_captured_ = false;
    copied_.reset();
}

void DepthSelector::remember_scene() noexcept {
    if (!scene_) return;
    if (auto scene = scene_()) {
        if (remembered_ != scene) {
            remembered_seen_ = false;
            remembered_captured_ = false;
        }
        remembered_ = scene;
    }
}

DepthChoice DepthSelector::offer(DepthCandidate candidate) noexcept {
    remember_scene();
    if (remembered_ && candidate.id == *remembered_) {
        remembered_seen_ = true;
        copied_ = candidate;
        return DepthChoice::Copy;
    }
    if (remembered_ && (remembered_captured_ || remembered_seen_)) return DepthChoice::Skip;
    return offer_largest(candidate);
}

DepthChoice DepthSelector::offer_largest(DepthCandidate candidate) noexcept {
    if (copied_ && area(candidate) < area(*copied_)) return DepthChoice::Skip;
    copied_ = candidate;
    return DepthChoice::Copy;
}
}
