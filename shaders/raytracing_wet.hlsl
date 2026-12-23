#include "weather_state.hlsl"

Texture2D<float4> wet_reflection : register(t3);

static const float wet_rain_start = 0.5;
static const float wet_rain_full = 0.8;
static const float wet_gain = 2.0;
static const float wet_depth_tolerance = 0.05;

float Wetness() {
    return saturate((WeatherCondition().z - wet_rain_start) / (wet_rain_full - wet_rain_start));
}

float WetLevel(float roughness) {
    return Wetness() * saturate((roughness - 0.5) * 2.0);
}

float4 WetTrace(int2 pixel, float3 position, float3 normal, float roughness) {
    float wet = WetLevel(roughness);
    if (wet <= 0.0) return 0.0;
    Reflection reflection = TraceReflection(pixel, position, normal);
    float alpha = saturate(reflection_strength * wet_gain * wet * reflection.weight);
    return float4(reflection.color * alpha, alpha);
}

int2 WetTexelPixel(int2 texel) {
    return ClampPixel(texel * 2);
}

float DepthSimilarity(float depth, float reference) {
    return exp(-abs(depth - reference) / max(wet_depth_tolerance * reference, 1e-3));
}

float3 ApplyWet(float3 color, int2 pixel, float view_depth) {
    float2 position = (float2(pixel) + 0.5) * 0.5 - 0.5;
    int2 base = int2(floor(position));
    float2 blend = position - float2(base);
    int2 limit = int2(ceil(size * 0.5)) - 1;
    float4 total = 0.0;
    float weights = 0.0;
    [unroll]
    for (uint corner = 0; corner < 4; ++corner) {
        int2 offset = int2(corner & 1, corner >> 1);
        int2 texel = clamp(base + offset, int2(0, 0), limit);
        float2 bilinear = lerp(1.0 - blend, blend, float2(offset));
        float weight = bilinear.x * bilinear.y
            * DepthSimilarity(LinearDepth(DeviceDepthAt(WetTexelPixel(texel))), view_depth) + 1e-5;
        total += wet_reflection.Load(int3(texel, 0)) * weight;
        weights += weight;
    }
    float4 reflection = total / weights;
    return color * (1.0 - reflection.a) + reflection.rgb;
}
