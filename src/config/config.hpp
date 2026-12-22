#pragma once

#include "upscale/upscale_mode.hpp"
#include "upscale/upscale_quality.hpp"

#include <iosfwd>
#include <string>

namespace neuralfx {
enum class TestMode { Hook, Copy, Fullscreen, Rcas, Photoreal, Raytracing };

struct PhotorealSettings {
    float exposure_ev = 0.10f;
    float contrast = 0.96f;
    float saturation = 0.84f;
    float clarity = 0.08f;
    float highlight_boost = 0.10f;
    float highlight_warmth = 0.18f;
    float shadow_coolness = 0.08f;
    float neural_strength = 0.0f;
    float black_level = 0.003f;
    float lut_strength = 0.0f;
    float grain_strength = 0.001f;
    float photoreal_sharpness = 0.15f;
    float tone_strength = 0.20f;
    float highlight_start = 0.45f;
    float highlight_end = 0.90f;
    float photographic_tone = 1.0f;
    float natural_color = 1.0f;
};

enum class DepthConvention { Standard, Reversed };
enum class DatasetCapture { Off, On };
enum class TraceDebugView { Off, Depth, Normals, Occlusion, Reflection };

struct RaytracingSettings {
    float reflection_strength = 0.30f;
    float occlusion_strength = 0.30f;
    float bounce_strength = 0.25f;
    float sky_fill = 0.5f;
    float occlusion_radius = 1.5f;
    float thickness = 0.5f;
    float max_distance = 250.0f;
    float near_plane = 0.19f;
    float far_plane = 5000.0f;
    float vertical_fov = 45.0f;
    float depth_floor = 0.01f;
    DepthConvention depth = DepthConvention::Reversed;
    TraceDebugView debug_view = TraceDebugView::Off;
};

struct Config {
    bool enabled = false;
    TestMode mode = TestMode::Hook;
    float sharpness = 0.65f;
    PhotorealSettings photoreal;
    RaytracingSettings raytracing;
    upscale::UpscaleMode upscale_mode = upscale::UpscaleMode::Auto;
    upscale::QualityProfile upscale_quality = upscale::QualityProfile::Off;
    DatasetCapture dataset_capture = DatasetCapture::Off;
    std::string lut_path;
};

Config load_config();
Config parse_config(std::istream& input);
void refresh_live_settings(Config& active, const Config& reloaded) noexcept;
}
