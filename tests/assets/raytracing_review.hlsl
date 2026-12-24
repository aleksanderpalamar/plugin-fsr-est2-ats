#include "raytracing_common.hlsl"
#include "raytracing_normals.hlsl"

float4 NormalsLinearMain(PixelInput input) : SV_Target {
    int2 pixel = int2(input.position.xy);
    float depth = DeviceDepthAt(pixel);
    if (IsBackground(depth)) return float4(0.0, 0.0, 0.0, 1.0);
    float3 position = ViewPosition(PixelUv(pixel), LinearDepth(depth));
    return float4(ViewNormal(pixel, position) * 0.5 + 0.5, 1.0);
}
