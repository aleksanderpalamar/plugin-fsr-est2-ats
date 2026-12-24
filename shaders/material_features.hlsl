#include "appearance_weights.hlsl"

float Brightness(float3 rgb) {
    return dot(rgb, float3(0.2126, 0.7152, 0.0722));
}

float4 Neighborhood(int2 pixel) {
    return float4(Brightness(SceneColorAt(pixel + int2(1, 0))),
        Brightness(SceneColorAt(pixel - int2(1, 0))),
        Brightness(SceneColorAt(pixel + int2(0, 1))),
        Brightness(SceneColorAt(pixel - int2(0, 1))));
}

float4 ClassifyMaterial(float3 rgb, float light, float4 neighbors, float slope) {
    float4 differences = light - neighbors;
    float activity = saturate(dot(abs(differences), float4(1, 1, 1, 1)));
    float chroma = max(rgb.r, max(rgb.g, rgb.b)) - min(rgb.r, min(rgb.g, rgb.b));
    float dark = saturate(max(max(differences.x, differences.y), max(differences.z, differences.w)));
    float bright = saturate(-min(min(differences.x, differences.y), min(differences.z, differences.w)));
    return saturate(MaterialScores(float4(rgb, activity), float4(slope, chroma, dark, bright)));
}
