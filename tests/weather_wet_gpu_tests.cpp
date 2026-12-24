#include "weather_scene.hpp"

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
constexpr Pixel asphalt{0.14f, 0.14f, 0.14f, 1.0f};
constexpr Pixel sunny{1.0f, 0.0f, 0.0f, 0.0f};
constexpr Pixel rain{0.0f, 0.0f, 1.0f, 0.0f};
constexpr Pixel sunset_misread_as_rain{0.35f, 0.0f, 0.58f, 0.07f};
constexpr Band near_ground{Surface::Ground, 3.0f, 5.0f};
constexpr Band far_ground{Surface::Ground, 6.0f, 10.5f};
}

void weather_wet_cases(Fixture& fixture) {
    auto road = floor_scene(asphalt, false, true);
    float dry = channel_gain(road, reflect(fixture, road, sunny), far_ground, 0);
    for (const Pixel& weather : {rain, sunset_misread_as_rain}) {
        auto output = reflect(fixture, road, weather);
        require_near(channel_gain(road, output, far_ground, 0), dry, 0.002f,
            "the plugin adds no wet mirror to distant asphalt; the game draws its own puddles");
        require_near(channel_gain(road, output, near_ground, 0), channel_gain(road, reflect(fixture, road, sunny),
            near_ground, 0), 0.002f, "the plugin adds no wet mirror to near asphalt");
    }
}
