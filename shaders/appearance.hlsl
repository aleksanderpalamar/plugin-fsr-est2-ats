#include "raytracing_common.hlsl"
#include "raytracing_normals.hlsl"
#include "material_features.hlsl"
#include "appearance_policy.hlsl"
#include "neural_inference.hlsl"
#include "detail_diffusion.hlsl"
#include "neural_motion.hlsl"

float3 SurfaceResidual(int2 pixel, float3 rgb, float light, float4 neighbors, float2 surface) {
    float4 differences = light - neighbors;
    float activity = saturate(dot(abs(differences), float4(1, 1, 1, 1)));
    float detail = clamp(dot(differences, float4(1, 1, 1, 1)), -1.0, 1.0);
    float4 materials = ClassifyMaterial(rgb, light, neighbors, surface.x);
    float confidence = max(max(materials.x, materials.y), max(materials.z, materials.w));
    float3 generated = GenerateAppearance(materials, float4(light, detail, surface));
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
    return (clamp(diffuse + specular, 0.0, 0.08) + clamp(textureDetail, -0.04, 0.04)) * mask;
}

float2 SurfaceOrientation(int2 pixel) {
    if (appearance_depth == 0) return float2(0.0, 0.0);
    float3 position = ViewPositionAt(pixel);
    float3 normal = ViewNormal(pixel, position);
    return float2(normal.y, pow(1.0 - saturate(dot(normal, -normalize(position))), 5.0));
}

float3 AppearanceResidual(int2 pixel, float3 rgb, float light, float4 neighbors) {
    float3 result = 0.0;
    bool background = false;
    if (appearance_depth != 0) background = IsBackground(DeviceDepthAt(pixel));
    if (!background) {
        result = SurfaceResidual(pixel, rgb, light, neighbors, SurfaceOrientation(pixel));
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
