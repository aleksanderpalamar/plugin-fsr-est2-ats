#ifndef RAYTRACING_MATERIAL_HLSL
#define RAYTRACING_MATERIAL_HLSL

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

#endif
