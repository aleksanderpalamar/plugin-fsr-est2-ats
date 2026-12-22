#include "screen_space_pass_fixture.hpp"

#include <cmath>

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
Projection measured_ets2_projection() {
    Projection projection;
    projection.near_plane = 0.19f;
    projection.tan_half_fov = std::tan(22.5f * 3.14159265f / 180.0f);
    projection.depth = DepthConvention::Reversed;
    projection.depth_floor = 0.01f;
    return projection;
}

RaytracingSettings default_settings(TraceDebugView view) {
    RaytracingSettings settings;
    settings.reflection_strength = 0.0f;
    settings.occlusion_strength = 0.0f;
    settings.bounce_strength = 0.0f;
    settings.debug_view = view;
    return settings;
}
}

void ets2_depth_cases(Fixture& fixture) {
    auto scene = make_scene(width, height, measured_ets2_projection());
    auto normals = run(fixture, scene, constants_for(default_settings(TraceDebugView::Normals)));
    const Pixel& ground = normals[scene.index(80, 100)];
    require_near(ground[1], 1.0f, 0.02f, "default projection reads ETS2 ground as pointing up");
    const Pixel& facing = normals[scene.index(80, 55)];
    require_near(facing[2], 0.0f, 0.02f, "default projection reads the ETS2 wall as facing the camera");
    auto depth = run(fixture, scene, constants_for(default_settings(TraceDebugView::Depth)));
    float wall_distance_seen = depth[scene.index(80, 55)][0] * RaytracingSettings{}.max_distance;
    require_near(wall_distance_seen, wall_distance, 0.3f, "default projection reads the ETS2 wall distance");
}
