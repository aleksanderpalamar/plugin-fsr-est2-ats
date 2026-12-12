SamplerState history_sampler : register(s0);
Texture2D<float4> previous_frame : register(t2);
Texture2D<float2> engine_motion : register(t3);

float3 Stabilize(int2 pixel, float light, float3 residual) {
    if (appearance_history == 0 || all(residual == 0.0)) return residual;
    float2 motion = engine_motion.Load(int3(pixel, 0));
    if (!all(isfinite(motion))) return residual;
    float2 prior = float2(pixel) + motion;
    if (any(prior < 0.0) || any(prior > size - 1.0)) return residual;
    float4 previous = previous_frame.SampleLevel(history_sampler, PixelUv(pixel) + motion * inverse_size, 0);
    float change = abs(previous.a - light);
    float3 difference = abs(previous.rgb - residual);
    float delta = max(difference.x, max(difference.y, difference.z));
    float learned = HistoryWeight(saturate(float2(change / 0.08, delta / 0.04)));
    return lerp(residual, previous.rgb, TemporalBlend(learned, change, delta));
}
