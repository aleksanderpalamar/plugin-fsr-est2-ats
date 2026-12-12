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

float4 ClassifyMaterial(float3 rgb, float light, float4 neighbors) {
    float activity = saturate(dot(abs(light - neighbors), float4(1, 1, 1, 1)));
    return saturate(MaterialScores(float4(rgb, activity)));
}
