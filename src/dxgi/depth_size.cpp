#include "dxgi/depth_size.hpp"

namespace neuralfx {
namespace {
constexpr double aspect_tolerance = 0.01;
}

bool accepts_depth_size(DepthSize depth, DepthSize output) noexcept {
    if (output.width == 0 || output.height == 0) return false;
    if (depth.width < output.width || depth.height < output.height) return false;
    double depth_aspect = static_cast<double>(depth.width) / depth.height;
    double output_aspect = static_cast<double>(output.width) / output.height;
    double difference = depth_aspect > output_aspect ? depth_aspect - output_aspect : output_aspect - depth_aspect;
    return difference <= output_aspect * aspect_tolerance;
}
}
