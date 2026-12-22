#pragma once

#include <cstdint>

namespace neuralfx {
struct DepthSize {
    std::uint32_t width;
    std::uint32_t height;
};

bool accepts_depth_size(DepthSize depth, DepthSize output) noexcept;
}
