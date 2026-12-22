#include "dataset/dataset_file.hpp"
#include "dataset/dataset_schedule.hpp"
#include "dataset/depth_resample.hpp"

#include <chrono>
#include <cstring>

using namespace neuralfx::dataset;
using namespace std::chrono_literals;

namespace {
int schedule_cases() {
    Schedule schedule{15s, 2};
    Schedule::Clock::time_point start{};
    if (!schedule.due(start)) return 1;
    schedule.record(start);
    if (schedule.due(start + 14s)) return 2;
    if (!schedule.due(start + 15s)) return 3;
    schedule.record(start + 15s);
    if (schedule.due(start + 60s)) return 4;
    return schedule.taken() == 2 ? 0 : 5;
}

int file_cases() {
    Frame frame;
    frame.header = {3, 2, 87, 41, 0.1f, 10000.0f, 55.0f, 1};
    frame.color.assign(3 * 2 * 4, 7);
    frame.depth.assign(3 * 2 * 4, 9);
    auto bytes = encode(frame);
    if (bytes.size() != sizeof(Header) + 8 + frame.color.size() + frame.depth.size()) return 10;
    if (std::memcmp(bytes.data(), "NFXD", 4) != 0) return 11;
    std::uint32_t version = 0;
    std::memcpy(&version, bytes.data() + 4, 4);
    if (version != 1) return 12;
    Header header{};
    std::memcpy(&header, bytes.data() + 8, sizeof(header));
    if (header.width != 3 || header.color_format != 87 || header.depth_format != 41) return 13;
    if (header.far_plane != 10000.0f || header.reversed_depth != 1) return 14;
    if (bytes[8 + sizeof(Header)] != 7 || bytes.back() != 9) return 15;
    frame.depth.pop_back();
    return encode(frame).empty() ? 0 : 16;
}

int resample_cases() {
    std::vector<std::uint8_t> source(4 * 2 * 2);
    for (std::uint8_t pixel = 0; pixel < 8; ++pixel)
        for (std::uint8_t byte = 0; byte < 2; ++byte) source[pixel * 2 + byte] = static_cast<std::uint8_t>(pixel * 10 + byte);
    auto smaller = resample_depth(source, {4, 2}, {2, 1}, 2);
    if (smaller.size() != 2 * 1 * 2) return 20;
    if (smaller[0] != 50 || smaller[1] != 51 || smaller[2] != 70 || smaller[3] != 71) return 21;
    if (resample_depth(source, {4, 2}, {4, 2}, 2) != source) return 22;
    if (!resample_depth(source, {4, 3}, {2, 1}, 2).empty()) return 23;
    return resample_depth(source, {4, 2}, {0, 1}, 2).empty() ? 0 : 24;
}
}

int main() {
    if (int result = schedule_cases()) return result;
    if (int result = resample_cases()) return result;
    return file_cases();
}
