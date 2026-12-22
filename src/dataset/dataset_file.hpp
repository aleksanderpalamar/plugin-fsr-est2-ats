#pragma once

#include <cstdint>
#include <vector>

namespace neuralfx::dataset {
struct Header {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t color_format = 0;
    std::uint32_t depth_format = 0;
    float near_plane = 0.0f;
    float far_plane = 0.0f;
    float vertical_fov = 0.0f;
    std::uint32_t reversed_depth = 0;
};
static_assert(sizeof(Header) == 32);

struct Frame {
    Header header;
    std::vector<std::uint8_t> color;
    std::vector<std::uint8_t> depth;
};

std::vector<std::uint8_t> encode(const Frame& frame);
}
