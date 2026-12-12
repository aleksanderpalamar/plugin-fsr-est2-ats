#include "raytracing_common.hlsl"
#include "raytracing_normals.hlsl"
#include "material_features.hlsl"
#include "appearance_policy.hlsl"
#include "neural_inference.hlsl"
#include "detail_diffusion.hlsl"
#include "neural_motion.hlsl"

float3 SurfaceResidual(int2 pixel, float3 rgb, float light, float4 neighbors, float slope) {
    float4 differences = light - neighbors;
    float activity = saturate(dot(abs(differences), float4(1, 1, 1, 1)));
    float detail = clamp(dot(differences, float4(1, 1, 1, 1)), -1.0, 1.0);
    float4 materials = ClassifyMaterial(rgb, light, neighbors);
    float confidence = max(max(materials.x, materials.y), max(materials.z, materials.w));
    float latent = (InterleavedGradientNoise(float2(pixel)) * 2.0 - 1.0)
        * smoothstep(0.01, 0.15, activity);
    float3 generated = GenerateAppearance(materials, float4(light, detail, slope, latent));
    float3 diffuse = rgb * clamp(generated.x, 0.0, 0.8) * 0.22;
    float specular = saturate(generated.y) * 0.10;
    float textureDetail = 0.0;
    if (activity > 0.01 && confidence > 0.45) {
        float sampled = SampleDetail(pixel, detail, materials);
        textureDetail = lerp(clamp(generated.z, -1.0, 1.0), sampled, 0.65)
            * 0.04 * smoothstep(0.01, 0.15, activity);
    }
    float mask = smoothstep(0.45, 0.85, confidence) * smoothstep(0.0, 0.04, light)
        * (1.0 - smoothstep(0.8, 1.0, light));
    return clamp(diffuse + specular + textureDetail, -0.04, 0.08) * mask;
}

float3 AppearanceResidual(int2 pixel, float3 rgb, float light, float4 neighbors) {
    float3 result = 0.0;
    bool background = false;
    if (appearance_depth != 0) background = IsBackground(DeviceDepthAt(pixel));
    if (!background) {
        float slope = 0.0;
        if (appearance_depth != 0) slope = ViewNormal(pixel, ViewPositionAt(pixel)).y;
        result = SurfaceResidual(pixel, rgb, light, neighbors, slope);
    }
    return result;
}

float4 AppearanceMain(PixelInput input) : SV_Target {
    int2 pixel = int2(input.position.xy);
    float3 rgb = saturate(SceneColorAt(pixel));
    float light = Brightness(rgb);
    float4 neighbors = Neighborhood(pixel);
    float recovery = LocalResidual(light, neighbors.z, neighbors.w, neighbors.x, neighbors.y, 1.0);
    float3 residual = AppearanceResidual(pixel, rgb, light, neighbors) + recovery;
    residual = clamp(residual, -0.06, 0.10);
    return float4(Stabilize(pixel, light, residual), light);
}
