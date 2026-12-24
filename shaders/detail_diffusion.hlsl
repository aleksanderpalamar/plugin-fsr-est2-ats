#include "detail_weights.hlsl"

float DetailStep(float state, float signal, float nextSignal, float2 condition) {
    float clean = PredictCleanDetail(float4(state, signal, condition));
    float noise = (state - signal * clean) * rsqrt(1.0 - signal * signal);
    return nextSignal * clean + sqrt(1.0 - nextSignal * nextSignal) * noise;
}

float ContentLatent(float detail, float activity) {
    return clamp(detail / max(activity, 0.0001), -1.0, 1.0);
}

float SampleDetail(float detail, float activity, float4 materials) {
    float roughness = saturate(dot(materials, float4(0.55, 0.68, 0.16, 0.24)));
    float2 condition = float2(detail, roughness);
    float state = ContentLatent(detail, activity);
    state = DetailStep(state, 0.08, 0.8, condition);
    state = DetailStep(state, 0.8, 0.99, condition);
    return clamp(PredictCleanDetail(float4(state, 0.99, condition)), -1.0, 1.0);
}
