#pragma once

#include <cstdint>
#include <vector>

namespace neuralfx::dataset {
struct Extent {
    std::uint32_t width;
    std::uint32_t height;
};

std::vector<std::uint8_t> resample_depth(const std::vector<std::uint8_t>& source, Extent from, Extent to,
    std::uint32_t pixel_bytes);
}
