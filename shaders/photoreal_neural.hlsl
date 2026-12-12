#include "neural_inference.hlsl"

float3 ApplyNeural(float3 color, float2 uv) {
    float3 result = color;
    if (neural_source != neural_none && neural_strength > 0.0) {
        float4 neural = neural_texture.SampleLevel(linear_sampler, uv, 0);
        float3 correction = neural_source == neural_unified
            ? neural.rgb
            : (neural.rgb * 2.0 - 1.0) * saturate(neural.a);
        result = max(color + correction * neural_strength, 0.0);
    }
    return result;
}
