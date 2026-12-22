#include "dataset/dataset_recorder.hpp"
#include "common/logger.hpp"
#include "dataset/dataset_file.hpp"
#include "dataset/depth_resample.hpp"
#include "upscale/texture_readback.hpp"

#include <array>
#include <chrono>
#include <fstream>
#include <string>

namespace neuralfx::dataset {
namespace {
constexpr std::array color_formats{DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM,
    DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, DXGI_FORMAT_B8G8R8A8_TYPELESS, DXGI_FORMAT_B8G8R8A8_UNORM,
    DXGI_FORMAT_B8G8R8A8_UNORM_SRGB};

bool supported_color(DXGI_FORMAT format) noexcept {
    for (auto candidate : color_formats)
        if (candidate == format) return true;
    return false;
}

std::filesystem::path frame_path(const std::filesystem::path& directory, unsigned index) {
    auto stamp = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return directory / ("frame-" + std::to_string(stamp) + "-" + std::to_string(index) + ".nfd");
}

std::vector<std::uint8_t> fitted_depth(const upscale::Readback& color, upscale::Readback& depth) {
    if (color.width == depth.width && color.height == depth.height) return std::move(depth.bytes);
    auto pixels = static_cast<std::size_t>(depth.width) * depth.height;
    if (!pixels || depth.bytes.size() % pixels) return {};
    auto pixel_bytes = static_cast<std::uint32_t>(depth.bytes.size() / pixels);
    return resample_depth(depth.bytes, {depth.width, depth.height}, {color.width, color.height}, pixel_bytes);
}

bool write_file(const std::filesystem::path& path, const std::vector<std::uint8_t>& bytes) {
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return file.good();
}
}

void Recorder::capture(ID3D11DeviceContext* context, ID3D11Texture2D* color, ID3D11Texture2D* depth,
    const RaytracingSettings& projection) noexcept {
    auto now = Schedule::Clock::now();
    if (!context || !color || !depth || !schedule_.due(now)) return;
    schedule_.record(now);
    try {
        if (save(context, color, depth, projection))
            log("Dataset: saved frame " + std::to_string(schedule_.taken()));
        else
            log("Dataset: frame " + std::to_string(schedule_.taken()) + " skipped");
    } catch (...) {
        log("Dataset: frame capture failed");
    }
}

bool Recorder::save(ID3D11DeviceContext* context, ID3D11Texture2D* color, ID3D11Texture2D* depth,
    const RaytracingSettings& projection) {
    auto image = upscale::read_texture(context, color);
    auto distance = upscale::read_texture(context, depth);
    if (!image || !distance || !supported_color(image->format)) return false;
    auto fitted = fitted_depth(*image, *distance);
    if (fitted.empty()) return false;
    Frame frame{{image->width, image->height, static_cast<std::uint32_t>(image->format),
        static_cast<std::uint32_t>(distance->format), projection.near_plane, projection.far_plane,
        projection.vertical_fov, static_cast<std::uint32_t>(projection.depth == DepthConvention::Reversed)},
        std::move(image->bytes), std::move(fitted)};
    auto bytes = encode(frame);
    if (bytes.empty()) return false;
    std::error_code error;
    std::filesystem::create_directories(directory_, error);
    return !error && write_file(frame_path(directory_, schedule_.taken()), bytes);
}
}
