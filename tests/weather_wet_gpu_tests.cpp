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
