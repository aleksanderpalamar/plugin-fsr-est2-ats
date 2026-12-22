#include "raytracing_screen.hlsl"
#include "weather_state.hlsl"

static const uint glint_samples = 3;
static const float glint_spread = 0.25;
static const float glint_sky_ratio = 1.2;
static const float glint_light_luma = 0.9;

float GlintSourceWeight(float3 source, bool sky) {
    float luma = dot(source, linear_luma);
    if (!sky) return saturate((luma - glint_light_luma) * 10.0);
    float ambient = max(dot(SkyRadiance(), linear_luma), minimum_sky);
    return saturate((luma / ambient - glint_sky_ratio) * 2.5);
}

float4 GlintAlong(float3 direction) {
    float2 uv = ProjectUv(float3(direction.xy, max(direction.z, 0.01)));
    int2 pixel = UvPixel(saturate(uv));
    float3 source = SceneColorAt(pixel);
    bool visible = direction.z > 0.01 && InsideUv(uv);
    float weight = visible ? GlintSourceWeight(source, IsBackground(DeviceDepthAt(pixel))) : 0.0;
    return float4(source, weight);
}

float3 GlintLight(int2 pixel, float3 reflected, float roughness) {
    float rotation = InterleavedGradientNoise(float2(pixel)) * full_turn;
    float3 light = 0.0;
    [unroll]
    for (uint index = 0; index < glint_samples; ++index) {
        float angle = rotation + full_turn * float(index) / float(glint_samples);
        float3 offset = float3(cos(angle), sin(angle), 0.0) * glint_spread * roughness;
        float4 sample = GlintAlong(normalize(reflected + offset));
        light += sample.rgb * sample.a;
    }
    return light / float(glint_samples);
}

float3 ApplyGlint(float3 color, int2 pixel, float3 position, float3 normal, float roughness) {
    float rough = saturate((roughness - 0.5) * 2.0);
    float weather = WeatherMix(float4(1.0, 0.25, 0.0, 0.5), 0.5);
    float3 view_direction = normalize(position);
    float surface = smoothstep(0.6, 0.9, normal.y);
    float sheen = reflection_strength * Fresnel(normal, view_direction) * rough * weather * surface;
    if (sheen <= 0.0) return color;
    float3 light = GlintLight(pixel, reflect(view_direction, normal), roughness);
    return color + max(light - color, 0.0) * saturate(sheen);
}
