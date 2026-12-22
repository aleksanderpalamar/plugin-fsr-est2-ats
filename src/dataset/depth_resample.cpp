#include "dataset/depth_resample.hpp"

#include <algorithm>
#include <cstring>

namespace neuralfx::dataset {
namespace {
std::uint32_t source_index(std::uint32_t target, std::uint32_t from, std::uint32_t to) {
    auto position = static_cast<std::uint64_t>(2 * target + 1) * from / (2 * static_cast<std::uint64_t>(to));
    return static_cast<std::uint32_t>(std::min<std::uint64_t>(position, from - 1));
}
}

std::vector<std::uint8_t> resample_depth(const std::vector<std::uint8_t>& source, Extent from, Extent to,
    std::uint32_t pixel_bytes) {
    if (!from.width || !from.height || !to.width || !to.height || !pixel_bytes) return {};
    if (source.size() != static_cast<std::size_t>(from.width) * from.height * pixel_bytes) return {};
    std::vector<std::uint8_t> result(static_cast<std::size_t>(to.width) * to.height * pixel_bytes);
    for (std::uint32_t y = 0; y < to.height; ++y) {
        auto row = static_cast<std::size_t>(source_index(y, from.height, to.height)) * from.width;
        for (std::uint32_t x = 0; x < to.width; ++x) {
            auto origin = (row + source_index(x, from.width, to.width)) * pixel_bytes;
            auto target = (static_cast<std::size_t>(y) * to.width + x) * pixel_bytes;
            std::memcpy(result.data() + target, source.data() + origin, pixel_bytes);
        }
    }
    return result;
}
}
