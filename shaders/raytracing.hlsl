#include "raytracing_common.hlsl"
#include "raytracing_normals.hlsl"
#include "raytracing_occlusion.hlsl"
#include "raytracing_reflection.hlsl"
#include "raytracing_debug.hlsl"

#include "material_features.hlsl"

static const float4 material_roughness = float4(0.9, 0.8, 0.25, 0.15);
static const float unknown_roughness = 0.7;

struct SurfaceResponse {
    float2 gain;
    float roughness;
};

SurfaceResponse MaterialResponse(int2 pixel, float3 rgb, float slope) {
    SurfaceResponse surface;
    surface.gain = 1.0;
    surface.roughness = unknown_roughness;
    if (neural_strength <= 0.0) return surface;
    float4 scores = ClassifyMaterial(rgb, Brightness(rgb), Neighborhood(pixel), slope);
    float2 response = float2(dot(scores, float4(0.12, 0.32, 0.04, -0.18)),
        dot(scores, float4(-0.12, -0.35, 0.32, 0.55)));
    float total = dot(scores, 1.0);
    surface.gain = 1.0 + neural_strength * clamp(response, -0.4, 0.6);
    surface.roughness = dot(scores, material_roughness) / max(total, 1.0)
        + (1.0 - saturate(total)) * unknown_roughness;
    return surface;
}

bool HasEffects() {
    return reflection_strength > 0.0 || occlusion_strength > 0.0 || bounce_strength > 0.0;
}

float4 TraceMain(PixelInput input) : SV_Target {
    int2 pixel = int2(input.position.xy);
    float4 original = scene_color.Load(int3(ClampPixel(pixel), 0));
    float3 color = DecodeColor(original.rgb);
    float device_depth = DeviceDepthAt(pixel);
    float view_depth = LinearDepth(device_depth);
    bool skipped = IsBackground(device_depth) || view_depth >= max_distance;
    if (debug_view != debug_off) return float4(DebugColor(pixel, view_depth, skipped), original.a);
    if (skipped || !HasEffects()) return float4(color, original.a);
    float3 position = ViewPosition(PixelUv(pixel), view_depth);
    float3 normal = ViewNormal(pixel, position);
    SurfaceResponse surface = MaterialResponse(pixel, color, normal.y);
    color = ApplyIndirect(color, pixel, position, normal, surface.gain.x);
    color = ApplyReflection(color, pixel, position, normal, surface.gain.y, surface.roughness);
    return float4(saturate(color), original.a);
}
