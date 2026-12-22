#include "weather_state.hlsl"

static const float wet_rain_start = 0.5;
static const float wet_rain_full = 0.8;
static const float wet_gain = 2.0;
static const float wet_streak_pixels = 6.0;
static const uint wet_streak_taps = 4;

float Wetness() {
    return saturate((WeatherCondition().z - wet_rain_start) / (wet_rain_full - wet_rain_start));
}

float3 StreakedReflection(float2 uv) {
    float3 total = 0.0;
    [unroll]
    for (uint tap = 0; tap < wet_streak_taps; ++tap) {
        float offset = (float(tap) + 0.5) / float(wet_streak_taps) - 0.5;
        float2 sample_uv = saturate(uv + float2(0.0, offset * wet_streak_pixels * 2.0 / size.y));
        total += SceneColorAt(UvPixel(sample_uv));
    }
    return total / float(wet_streak_taps);
}

float3 ApplyWet(float3 color, int2 pixel, float3 position, float3 normal, float roughness) {
    float wet = Wetness() * saturate((roughness - 0.5) * 2.0);
    if (wet <= 0.0) return color;
    Reflection reflection = TraceReflection(pixel, position, normal);
    if (reflection.weight <= 0.0) return color;
    float blend = saturate(reflection_strength * wet_gain * wet * reflection.weight);
    return lerp(color, StreakedReflection(reflection.uv), blend);
}
