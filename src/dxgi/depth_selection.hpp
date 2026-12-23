#pragma once

#include <cstdint>
#include <functional>
#include <optional>

namespace neuralfx {
struct DepthCandidate {
    std::uint64_t id = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

enum class DepthChoice { Copy, Skip };

class DepthSelector {
public:
    using SceneDepth = std::function<std::optional<std::uint64_t>()>;

    explicit DepthSelector(SceneDepth scene = {}) : scene_(std::move(scene)) {}
    void set_scene(SceneDepth scene) { scene_ = std::move(scene); }
    void begin_frame() noexcept;
    void reset() noexcept;
    DepthChoice offer(DepthCandidate candidate) noexcept;

private:
    void remember_scene() noexcept;
    DepthChoice offer_largest(DepthCandidate candidate) noexcept;

    SceneDepth scene_;
    std::optional<std::uint64_t> remembered_;
    bool remembered_seen_ = false;
    bool remembered_captured_ = false;
    std::optional<DepthCandidate> copied_;
};
}
