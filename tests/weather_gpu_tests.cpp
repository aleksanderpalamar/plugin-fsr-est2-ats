#include "common/logger.hpp"
#include "gpu/shader_compiler.hpp"
#include "renderer/weather_pass.hpp"
#include "weather_scene.hpp"

#include <algorithm>
#include <string>

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
constexpr Pixel blue_sky{0.25f, 0.45f, 0.95f, 1.0f};
constexpr Pixel gray_sky{0.7f, 0.72f, 0.75f, 1.0f};
constexpr Pixel sunny{1.0f, 0.0f, 0.0f, 0.0f};
constexpr Band ground_before_wall{Surface::Ground, 6.0f, 10.5f};
const std::array<const char*, 4> names{"sunny", "overcast", "rain", "night"};
const WeatherLook sunny_look{blue_sky, {0.6f, 0.55f, 0.5f, 1}, {0.2f, 0.2f, 0.2f, 1}, Pixel{0.03f, 0.03f, 0.035f, 1}};
const WeatherLook rain_look{{0.6f, 0.62f, 0.65f, 1}, {0.25f, 0.24f, 0.23f, 1}, {0.04f, 0.04f, 0.045f, 1},
    std::nullopt, Pixel{0.3f, 0.31f, 0.33f, 1}};

struct WeatherRig {
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11Buffer> constants;
    WeatherPass pass;
};

void prepare(Fixture& fixture, WeatherRig& rig) {
    auto* device = fixture.gpu.device.Get();
    auto shaders = module_directory() / L"NeuralFX" / L"shaders";
    require(SUCCEEDED(create_vertex_shader(device, shaders / L"fullscreen.hlsl", "VSMain", rig.vertex)), "vertex shader");
    auto constants = constants_for(settings_for(Projection{}));
    D3D11_BUFFER_DESC description{sizeof(constants), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    D3D11_SUBRESOURCE_DATA data{&constants, 0, 0};
    require(SUCCEEDED(device->CreateBuffer(&description, &data, &rig.constants)), "constants");
    require(SUCCEEDED(rig.pass.initialize(device, shaders)), "weather pass");
}

Pixel observe(Fixture& fixture, WeatherRig& rig, const SyntheticScene& scene, int frames = 1) {
    auto* device = fixture.gpu.device.Get();
    auto color = float_color(fixture, scene);
    auto depth = create_input(device, width, height, DXGI_FORMAT_R32_FLOAT,
        scene.device_depth.data(), static_cast<UINT>(width * sizeof(float)));
    WeatherState state{};
    for (int frame = 0; frame < frames; ++frame)
        state = rig.pass.render(fixture.gpu.context.Get(), {rig.vertex.Get(), color.Get(), depth.Get(), rig.constants.Get()});
    require(state.texture != nullptr, "weather state rendered");
    auto texels = read_pixels(fixture.gpu, state.texture, WeatherPass::state_width, 1);
    require(texels.has_value(), "weather state read");
    const Pixel& condition = (*texels)[0];
    require_near(condition[0] + condition[1] + condition[2] + condition[3], 1.0f, 1e-3f, "probabilities sum to one");
    require_near((*texels)[1][3], 1.0f, 1e-6f, "sky color recorded");
    return condition;
}

size_t dominant(const Pixel& condition) {
    return static_cast<size_t>(std::max_element(condition.begin(), condition.end()) - condition.begin());
}

size_t classify(Fixture& fixture, const SyntheticScene& scene) {
    WeatherRig rig;
    prepare(fixture, rig);
    return dominant(observe(fixture, rig, scene));
}

void require_condition(Fixture& fixture, const WeatherLook& look, size_t expected) {
    size_t found = classify(fixture, weather_scene(look));
    require(found == expected, std::string("scene recognized as ") + names[expected] + " (found " + names[found] + ")");
}

}

void weather_condition_cases(Fixture& fixture) {
    require_condition(fixture, sunny_look, 0);
    require_condition(fixture, {gray_sky, {0.35f, 0.33f, 0.32f, 1}, {0.12f, 0.12f, 0.12f, 1}}, 1);
    require_condition(fixture, rain_look, 2);
    require_condition(fixture, {{0.002f, 0.003f, 0.007f, 1}, {0.01f, 0.01f, 0.01f, 1}, {0.005f, 0.005f, 0.005f, 1},
        std::nullopt, std::nullopt, Pixel{1.0f, 0.8f, 0.5f, 1}}, 3);
}

void weather_stability_cases(Fixture& fixture) {
    auto sunny_scene = weather_scene(sunny_look);
    auto rain_scene = weather_scene(rain_look);
    WeatherRig rig;
    prepare(fixture, rig);
    require(dominant(observe(fixture, rig, sunny_scene)) == 0, "stability starts sunny");
    require(dominant(observe(fixture, rig, rain_scene, 30)) == 0, "half a second of rain-like frames keeps the sunny state");
    require(dominant(observe(fixture, rig, rain_scene, 1500)) == 2, "sustained rain replaces the sunny state");
}

void weather_reflection_cases(Fixture& fixture) {
    constexpr Pixel asphalt{0.14f, 0.14f, 0.14f, 1.0f};
    auto plain = floor_scene(asphalt, false, true);
    require_near(channel_gain(plain, reflect(fixture, plain, sunny), ground_before_wall, 0), 0.0f, 0.002f,
        "dry asphalt does not mirror the red wall");
    auto sun = floor_scene(asphalt, true, true);
    require_near(channel_gain(sun, reflect(fixture, sun, sunny), ground_before_wall, 1), 0.0f, 0.002f,
        "asphalt gets no sun glint from the plugin");
    auto paint = floor_scene({0.04f, 0.07f, 0.68f, 1.0f}, false);
    require_near(channel_gain(paint, reflect(fixture, paint, sunny), ground_before_wall, 0), 0.0f, 0.002f,
        "paint does not mirror the red wall");
}
