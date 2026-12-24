static const uint indirect_rays = 6;
static const uint indirect_steps = 8;
static const float indirect_hit_bias = 0.02;
static const float golden_ratio = 0.61803399;

#include "raytracing_screen.hlsl"
#include "sky_tint.hlsl"
#include "weather_state.hlsl"

struct IndirectLight {
    float occlusion;
    float3 radiance;
};

float3 CosineDirection(float3 normal, float2 random) {
    float3 helper = abs(normal.y) < 0.99 ? float3(0.0, 1.0, 0.0) : float3(1.0, 0.0, 0.0);
    float3 tangent = normalize(cross(helper, normal));
    float3 bitangent = cross(normal, tangent);
    float radius = sqrt(random.x);
    float angle = full_turn * random.y;
    return normalize(tangent * (radius * cos(angle)) + bitangent * (radius * sin(angle))
        + normal * sqrt(max(0.0, 1.0 - random.x)));
}

float3 SkyAlong(float3 direction) {
    float3 radiance = SkyRadiance();
    float2 uv = ProjectUv(float3(direction.xy, max(direction.z, 0.01)));
    int2 pixel = UvPixel(saturate(uv));
    bool visible = direction.z > 0.01 && InsideUv(uv) && IsBackground(DeviceDepthAt(pixel));
    return visible ? max(SceneColorAt(pixel), minimum_sky) : radiance;
}

float3 IndirectRayEnd(float3 origin, float3 direction) {
    float reach = occlusion_radius;
    if (direction.z < 0.0) reach = min(reach, (origin.z - near_plane) * 0.99 / -direction.z);
    return origin + direction * reach;
}

float4 TraceIndirectRay(float3 origin, float3 direction, float jitter) {
    float3 end = IndirectRayEnd(origin, direction);
    [loop]
    for (uint step_index = 0; step_index < indirect_steps; ++step_index) {
        float3 marched = lerp(origin, end, (float(step_index) + jitter) / float(indirect_steps));
        float2 uv = ProjectUv(marched);
        if (!InsideUv(uv)) break;
        int2 sample_pixel = UvPixel(uv);
        float device_depth = DeviceDepthAt(sample_pixel);
        if (IsBackground(device_depth)) break;
        float scene = LinearDepth(device_depth);
        if (scene < marched.z - indirect_hit_bias && scene > marched.z - thickness)
            return float4(SceneColorAt(sample_pixel), 1.0);
    }
    return float4(SkyAlong(direction), 0.0);
}

IndirectLight TraceIndirect(int2 pixel, float3 position, float3 normal) {
    IndirectLight light;
    light.occlusion = 0.0;
    light.radiance = 0.0;
    float2 random = float2(InterleavedGradientNoise(float2(pixel)),
        InterleavedGradientNoise(float2(pixel.yx) + 17.0));
    float3 origin = position + normal * max(indirect_hit_bias, 0.002 * position.z);
    [loop]
    for (uint ray = 0; ray < indirect_rays; ++ray) {
        float2 sequence = frac(random + float2(golden_ratio, 1.0 / float(indirect_rays)) * float(ray));
        float jitter = InterleavedGradientNoise(float2(pixel) + float(ray) * 7.0);
        float4 sample = TraceIndirectRay(origin, CosineDirection(normal, sequence), jitter);
        light.occlusion += sample.a;
        light.radiance += sample.rgb;
    }
    light.occlusion /= float(indirect_rays);
    light.radiance /= float(indirect_rays);
    return light;
}

float3 ApplyIndirect(float3 color, int2 pixel, float3 position, float3 normal, float gain) {
    if (occlusion_strength <= 0.0 && bounce_strength <= 0.0) return color;
    IndirectLight light = TraceIndirect(pixel, position, normal);
    float3 relative = clamp(light.radiance / SkyRadiance(), 0.0, 2.0);
    float brightness = dot(relative, linear_luma);
    float lost = saturate(1.0 - brightness);
    float3 tint = relative / max(brightness, 0.05) - 1.0;
    float loss = occlusion_strength * WeatherMix(float4(0.8, 1.25, 1.25, 0.5), 1.0) * lost;
    float3 fill = loss > 0.0 && sky_fill > 0.0 ? SkyTint() * sky_fill * loss : 0.0;
    float bounce = bounce_strength * gain * WeatherMix(float4(1.0, 0.8, 0.8, 0.5), 1.0) * light.occlusion;
    return color * max(1.0 - loss + fill, 0.0) * max(1.0 + bounce * tint, 0.0);
}
