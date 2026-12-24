#ifndef RAYTRACING_MATERIAL_HLSL
#define RAYTRACING_MATERIAL_HLSL

#include "material_features.hlsl"

float BounceGain(int2 pixel, float3 rgb, float slope) {
    if (neural_strength <= 0.0) return 1.0;
    float4 scores = ClassifyMaterial(rgb, Brightness(rgb), Neighborhood(pixel), slope);
    float response = dot(scores, float4(0.12, 0.32, 0.04, -0.18));
    return 1.0 + neural_strength * clamp(response, -0.4, 0.6);
}

#endif
