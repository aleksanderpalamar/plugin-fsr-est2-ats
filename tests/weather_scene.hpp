#pragma once

#include "screen_space_pass_fixture.hpp"

#include <array>
#include <cmath>
#include <optional>

namespace neuralfx::testing {
struct WeatherLook {
    Pixel sky;
    Pixel wall;
    Pixel ground;
    std::optional<Pixel> shadow;
    std::optional<Pixel> puddles;
    std::optional<Pixel> lamps;
};

inline float texture_noise(UINT x, UINT y) {
    double value = std::sin(x * 12.9898 + y * 78.233) * 43758.5453;
    return 0.75f + 0.5f * static_cast<float>(value - std::floor(value));
}

inline Pixel scaled(const Pixel& color, float factor) {
    return {std::fmin(color[0] * factor, 1.0f), std::fmin(color[1] * factor, 1.0f),
        std::fmin(color[2] * factor, 1.0f), 1.0f};
}

inline Pixel look_color(const WeatherLook& look, Surface surface, UINT x, UINT y) {
    if (surface == Surface::Sky) return look.sky;
    if (surface == Surface::Wall) {
        bool lamp = look.lamps && y >= 56 && y < 64 && x >= 20 && x < 140 && x % 20 < 6;
        return lamp ? *look.lamps : look.wall;
    }
    if (look.shadow && y >= 100 && x < 80) return *look.shadow;
    if (look.puddles && y >= 95 && (y - 95) % 6 == 0) return *look.puddles;
    return look.ground;
}

inline constexpr UINT cabin_sky_rows = 10;

inline void cover_sky_like_a_cabin(SyntheticScene& scene) {
    for (UINT x = 0; x < width; ++x) {
        UINT wall_row = 0;
        while (wall_row < height && scene.surfaces[scene.index(x, wall_row)] != Surface::Wall) ++wall_row;
        if (wall_row == height) continue;
        size_t wall = scene.index(x, wall_row);
        for (UINT y = cabin_sky_rows; y < wall_row; ++y) {
            size_t index = scene.index(x, y);
            scene.surfaces[index] = Surface::Wall;
            scene.device_depth[index] = scene.device_depth[wall];
            scene.view_depth[index] = scene.view_depth[wall];
        }
    }
}

inline SyntheticScene weather_scene(const WeatherLook& look) {
    auto scene = make_scene(width, height, Projection{});
    cover_sky_like_a_cabin(scene);
    for (UINT y = 0; y < height; ++y) {
        for (UINT x = 0; x < width; ++x) {
            size_t index = scene.index(x, y);
            Pixel color = look_color(look, scene.surfaces[index], x, y);
            bool textured = scene.surfaces[index] != Surface::Sky;
            scene.color[index] = textured ? scaled(color, texture_noise(x, y)) : color;
        }
    }
    return scene;
}

inline ComPtr<ID3D11ShaderResourceView> weather_override(ID3D11Device* device,
    const Pixel& condition, const Pixel& sky) {
    std::array<Pixel, 2> texels{condition, sky};
    return create_input(device, 2, 1, DXGI_FORMAT_R32G32B32A32_FLOAT, texels.data(), sizeof(texels));
}

inline std::vector<Pixel> reflect(Fixture& fixture, const SyntheticScene& scene, const Pixel& condition) {
    auto* device = fixture.gpu.device.Get();
    auto settings = settings_for(Projection{});
    settings.reflection_strength = 1.0f;
    auto color = float_color(fixture, scene);
    auto depth = create_input(device, width, height, DXGI_FORMAT_R32_FLOAT,
        scene.device_depth.data(), static_cast<UINT>(width * sizeof(float)));
    auto weather = weather_override(device, condition, {0.5f, 0.6f, 0.8f, 1.0f});
    auto target = create_float_target(device, width, height);
    require(color && depth && weather && target, "reflection resources");
    auto constants = constants_for(settings);
    constants.neural_strength = 1.0f;
    fixture.pass.render(fixture.gpu.context.Get(),
        {color.Get(), depth.Get(), target->view.Get(), width, height, weather.Get()}, constants);
    auto pixels = read_pixels(fixture.gpu, target->texture.Get(), width, height);
    require(pixels.has_value(), "reflection read back");
    return *pixels;
}

inline SyntheticScene floor_scene(const Pixel& floor, bool sun, bool textured = false) {
    auto scene = make_scene(width, height, Projection{});
    for (size_t index = 0; index < scene.color.size(); ++index) {
        UINT x = static_cast<UINT>(index % width);
        UINT y = static_cast<UINT>(index / width);
        if (scene.surfaces[index] == Surface::Ground)
            scene.color[index] = textured ? scaled(floor, texture_noise(x, y)) : floor;
        if (sun && scene.surfaces[index] == Surface::Sky && y >= 30 && y < 49)
            scene.color[index] = {1.0f, 1.0f, 1.0f, 1.0f};
    }
    return scene;
}
}
