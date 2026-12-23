#include "weather_scene.hpp"

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
constexpr Pixel night_sky{0.002f, 0.003f, 0.007f, 1.0f};
constexpr Pixel night{0.0f, 0.0f, 0.0f, 1.0f};

std::vector<Pixel> occlude_at_night(Fixture& fixture, const SyntheticScene& scene) {
    auto* device = fixture.gpu.device.Get();
    auto settings = settings_for(Projection{});
    settings.occlusion_strength = 1.0f;
    settings.sky_fill = 0.0f;
    auto color = float_color(fixture, scene);
    auto depth = create_input(device, width, height, DXGI_FORMAT_R32_FLOAT,
        scene.device_depth.data(), static_cast<UINT>(width * sizeof(float)));
    auto weather = weather_override(device, night, night_sky);
    auto target = create_float_target(device, width, height);
    require(color && depth && weather && target, "night resources");
    fixture.pass.render(fixture.gpu.context.Get(),
        {color.Get(), depth.Get(), target->view.Get(), width, height, weather.Get()}, constants_for(settings));
    auto pixels = read_pixels(fixture.gpu, target->texture.Get(), width, height);
    require(pixels.has_value(), "night output read back");
    return *pixels;
}
}

void night_sky_occlusion_cases(Fixture& fixture) {
    constexpr Band open_ground{Surface::Ground, 3.0f, 5.0f};
    auto scene = make_scene(width, height, Projection{});
    for (size_t index = 0; index < scene.color.size(); ++index) {
        if (scene.surfaces[index] == Surface::Sky) scene.color[index] = night_sky;
        if (scene.surfaces[index] == Surface::Ground) scene.color[index] = {0.5f, 0.5f, 0.5f, 1.0f};
    }
    require_near(channel_gain(scene, occlude_at_night(fixture, scene), open_ground, 1), 0.0f, 0.002f,
        "open ground under a visible night sky is not occluded");
}
