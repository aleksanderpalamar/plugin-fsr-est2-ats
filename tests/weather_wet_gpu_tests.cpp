#include "weather_scene.hpp"

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
constexpr Pixel asphalt{0.14f, 0.14f, 0.14f, 1.0f};
constexpr Pixel sunny{1.0f, 0.0f, 0.0f, 0.0f};
constexpr Pixel overcast{0.0f, 1.0f, 0.0f, 0.0f};
constexpr Pixel rain{0.0f, 0.0f, 1.0f, 0.0f};
constexpr Band near_ground{Surface::Ground, 3.0f, 5.0f};
constexpr Band far_ground{Surface::Ground, 6.0f, 10.5f};
constexpr Band wall{Surface::Wall, 0.0f, 100.0f};

SyntheticScene striped_wall_scene() {
    auto scene = floor_scene(asphalt, false);
    for (UINT y = 0; y < height; ++y)
        for (UINT x = 0; x < width; ++x) {
            size_t index = scene.index(x, y);
            if (scene.surfaces[index] == Surface::Wall && (x / 2) % 2 == 0) scene.color[index] = {0.02f, 0.02f, 0.02f, 1.0f};
        }
    return scene;
}

float horizontal_flicker(const SyntheticScene& scene, const std::vector<Pixel>& output, const Band& band) {
    return average(scene, band, [&](size_t index) {
        size_t next = index + 1;
        if (scene.surfaces[next] != scene.surfaces[index]) return 0.0f;
        return std::abs((output[next][0] - scene.color[next][0]) - (output[index][0] - scene.color[index][0]));
    });
}
}

void weather_wet_cases(Fixture& fixture) {
    auto road = floor_scene(asphalt, false, true);
    auto wet = reflect(fixture, road, rain);
    float distant = channel_gain(road, wet, far_ground, 0);
    float close = channel_gain(road, wet, near_ground, 0);
    require_above(distant, 0.01f, "wet asphalt reflects the red wall in rain");
    require_above(distant, close * 2.0f, "wet asphalt reflects more at grazing angles than near the camera");
    require_near(channel_gain(road, reflect(fixture, road, overcast), far_ground, 0), 0.0f, 0.01f,
        "overcast asphalt stays dry");
    require_near(channel_gain(road, reflect(fixture, road, sunny), far_ground, 0), 0.0f, 0.01f,
        "sunny asphalt stays dry");
}

void weather_wet_denoise_cases(Fixture& fixture) {
    auto scene = striped_wall_scene();
    auto wet = reflect(fixture, scene, rain);
    require_above(channel_gain(scene, wet, far_ground, 0), 0.01f, "striped wall is reflected in rain");
    require(horizontal_flicker(scene, wet, far_ground) < 0.004f,
        "denoised wet reflection has no pixel-to-pixel stripes (measured " +
        std::to_string(horizontal_flicker(scene, wet, far_ground)) + ")");
    require_near(channel_gain(scene, wet, wall, 0), 0.0f, 0.001f, "wet reflection does not spill onto the wall");
}
