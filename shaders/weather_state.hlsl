#ifndef WEATHER_STATE_HLSL
#define WEATHER_STATE_HLSL

Texture2D<float4> weather_state : register(t2);

static const float3 neutral_sky = float3(0.5, 0.5, 0.5);
static const float minimum_sky = 0.02;

float4 WeatherCondition() {
    float4 condition = weather_state.Load(int3(0, 0, 0));
    return dot(condition, 1.0) > 0.5 ? condition : 0.0;
}

float WeatherMix(float4 values, float fallback) {
    float4 condition = WeatherCondition();
    return dot(condition, 1.0) > 0.5 ? dot(condition, values) : fallback;
}

float3 SkyRadiance() {
    float4 sky = weather_state.Load(int3(1, 0, 0));
    return sky.a > 0.5 ? max(sky.rgb, minimum_sky) : neutral_sky;
}

#endif
