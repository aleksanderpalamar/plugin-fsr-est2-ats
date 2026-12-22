#include "dataset/dataset_file.hpp"


namespace neuralfx::dataset {
namespace {
constexpr char magic[4]{'N', 'F', 'X', 'D'};
constexpr std::uint32_t version = 1;
constexpr std::size_t color_bytes = 4;

bool consistent(const Frame& frame) noexcept {
    std::size_t pixels = static_cast<std::size_t>(frame.header.width) * frame.header.height;
    if (pixels == 0 || frame.color.size() != pixels * color_bytes) return false;
    std::size_t depth = frame.depth.size();
    return depth == pixels * 4 || depth == pixels * 8;
}

void append(std::vector<std::uint8_t>& bytes, const void* data, std::size_t size) {
    auto* first = static_cast<const std::uint8_t*>(data);
    bytes.insert(bytes.end(), first, first + size);
}
}

std::vector<std::uint8_t> encode(const Frame& frame) {
    if (!consistent(frame)) return {};
    std::vector<std::uint8_t> bytes;
    bytes.reserve(sizeof(magic) + sizeof(version) + sizeof(Header) + frame.color.size() + frame.depth.size());
    append(bytes, magic, sizeof(magic));
    append(bytes, &version, sizeof(version));
    append(bytes, &frame.header, sizeof(Header));
    append(bytes, frame.color.data(), frame.color.size());
    append(bytes, frame.depth.data(), frame.depth.size());
    return bytes;
}
}
