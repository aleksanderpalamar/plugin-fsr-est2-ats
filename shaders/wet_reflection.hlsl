#include "raytracing_common.hlsl"
#include "raytracing_normals.hlsl"
#include "raytracing_reflection.hlsl"
#include "raytracing_material.hlsl"

static const int wet_horizontal_radius = 3;
static const int wet_vertical_radius = 4;
static const int wet_vertical_step = 2;

float4 WetTraceMain(PixelInput input) : SV_Target {
    int2 pixel = WetTexelPixel(int2(input.position.xy));
    float device_depth = DeviceDepthAt(pixel);
    float view_depth = LinearDepth(device_depth);
    if (IsBackground(device_depth) || view_depth >= max_distance || reflection_strength <= 0.0) return 0.0;
    float3 position = ViewPosition(PixelUv(pixel), view_depth);
    float3 normal = ViewNormal(pixel, position);
    float3 color = DecodeColor(scene_color.Load(int3(pixel, 0)).rgb);
    return WetTrace(pixel, position, normal, MaterialResponse(pixel, color, normal.y).roughness);
}

float4 WetBlur(int2 texel, int2 direction, int radius, int step) {
    float reference = LinearDepth(DeviceDepthAt(WetTexelPixel(texel)));
    int2 limit = int2(ceil(size * 0.5)) - 1;
    float spread = float(radius * step) * 0.5;
    float4 total = 0.0;
    float weights = 0.0;
    [loop]
    for (int tap = -radius; tap <= radius; ++tap) {
        float distance = float(tap * step);
        int2 sample_texel = clamp(texel + direction * tap * step, int2(0, 0), limit);
        float depth = LinearDepth(DeviceDepthAt(WetTexelPixel(sample_texel)));
        float weight = exp(-0.5 * distance * distance / (spread * spread)) * DepthSimilarity(depth, reference);
        total += wet_reflection.Load(int3(sample_texel, 0)) * weight;
        weights += weight;
    }
    return total / max(weights, 1e-5);
}

float4 WetBlurHorizontalMain(PixelInput input) : SV_Target {
    return WetBlur(int2(input.position.xy), int2(1, 0), wet_horizontal_radius, 1);
}

float4 WetBlurVerticalMain(PixelInput input) : SV_Target {
    return WetBlur(int2(input.position.xy), int2(0, 1), wet_vertical_radius, wet_vertical_step);
}
