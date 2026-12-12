#include "raytracing_common.hlsl"
#include "raytracing_normals.hlsl"
#include "appearance_weights.hlsl"
#include "appearance_policy.hlsl"

Texture2D<float4> previous_frame : register(t2);

float Brightness(float3 rgb) {
    return dot(rgb, float3(0.2126, 0.7152, 0.0722));
}

float4 Neighborhood(int2 pixel) {
    return float4(Brightness(SceneColorAt(pixel + int2(1, 0))),
        Brightness(SceneColorAt(pixel - int2(1, 0))),
        Brightness(SceneColorAt(pixel + int2(0, 1))),
        Brightness(SceneColorAt(pixel - int2(0, 1))));
}

float3 AppearanceResidual(int2 pixel, float3 rgb, float light) {
    float slope = 0.0;
    if (appearance_depth != 0) {
        if (IsBackground(DeviceDepthAt(pixel))) return 0.0;
        slope = ViewNormal(pixel, ViewPositionAt(pixel)).y;
    }
    float4 differences = light - Neighborhood(pixel);
    float activity = saturate(dot(abs(differences), float4(1, 1, 1, 1)));
    float detail = clamp(dot(differences, float4(1, 1, 1, 1)), -1.0, 1.0);
    float4 materials = saturate(MaterialScores(float4(rgb, activity)));
    float confidence = max(max(materials.x, materials.y), max(materials.z, materials.w));
    float latent = (InterleavedGradientNoise(float2(pixel)) * 2.0 - 1.0)
        * smoothstep(0.01, 0.15, activity);
    float3 generated = GenerateAppearance(materials, float4(light, detail, slope, latent));
    float3 diffuse = rgb * clamp(generated.x, 0.0, 0.8) * 0.22;
    float specular = saturate(generated.y) * 0.10;
    float textureDetail = clamp(generated.z, -1.0, 1.0) * 0.04 * smoothstep(0.01, 0.15, activity);
    float mask = smoothstep(0.45, 0.85, confidence) * smoothstep(0.0, 0.04, light)
        * (1.0 - smoothstep(0.8, 1.0, light));
    return clamp(diffuse + specular + textureDetail, -0.04, 0.08) * mask;
}

float3 Stabilize(int2 pixel, float light, float3 residual) {
    if (appearance_history == 0 || all(residual == 0.0)) return residual;
    float4 best = previous_frame.Load(int3(pixel, 0));
    float score = abs(best.a - light);
    [unroll]
    for (int y = -1; y <= 1; ++y) {
        [unroll]
        for (int x = -1; x <= 1; ++x) {
            float4 sampleValue = previous_frame.Load(int3(ClampPixel(pixel + int2(x, y)), 0));
            float cost = abs(sampleValue.a - light) + 0.003 * float(abs(x) + abs(y));
            if (cost < score) {
                score = cost;
                best = sampleValue;
            }
        }
    }
    float change = abs(best.a - light);
    float3 difference = abs(best.rgb - residual);
    float delta = max(difference.x, max(difference.y, difference.z));
    float learned = HistoryWeight(saturate(float2(change / 0.08, delta / 0.04)));
    return lerp(residual, best.rgb, TemporalBlend(learned, change, delta));
}

float4 AppearanceMain(PixelInput input) : SV_Target {
    int2 pixel = int2(input.position.xy);
    float3 rgb = saturate(SceneColorAt(pixel));
    float light = Brightness(rgb);
    float3 residual = AppearanceResidual(pixel, rgb, light);
    return float4(Stabilize(pixel, light, residual), light);
}
