Texture2D<float4> previous_frame : register(t2);

float PreviousLight(int2 pixel) {
    return previous_frame.Load(int3(ClampPixel(pixel), 0)).a;
}

float MotionCost(int2 pixel, float light, float4 neighbors) {
    float4 prior = float4(PreviousLight(pixel + int2(1, 0)), PreviousLight(pixel - int2(1, 0)),
        PreviousLight(pixel + int2(0, 1)), PreviousLight(pixel - int2(0, 1)));
    return abs(PreviousLight(pixel) - light) + dot(abs(neighbors - prior), float4(0.25, 0.25, 0.25, 0.25));
}

int2 EstimateMotion(int2 pixel, float light, float4 neighbors) {
    int2 offset = int2(0, 0);
    float best = MotionCost(pixel, light, neighbors);
    if (best < 0.005) return offset;
    [loop]
    for (int stride = 4; stride > 0; stride /= 2) {
        int2 origin = offset;
        [unroll]
        for (int i = 0; i < 4; ++i) {
            int signValue = i % 2 == 0 ? 1 : -1;
            int2 stepVector = i < 2 ? int2(signValue, 0) : int2(0, signValue);
            int2 candidate = origin + stride * stepVector;
            if (!InsideScreen(pixel + candidate)) continue;
            float cost = MotionCost(pixel + candidate, light, neighbors)
                + 0.001 * float(abs(candidate.x) + abs(candidate.y));
            if (cost < best) {
                offset = candidate;
                best = cost;
            }
        }
    }
    return offset;
}

float3 Stabilize(int2 pixel, float light, float4 neighbors, float3 residual) {
    if (appearance_history == 0 || all(residual == 0.0)) return residual;
    int2 prior = pixel + EstimateMotion(pixel, light, neighbors);
    float4 previous = previous_frame.Load(int3(prior, 0));
    float change = MotionCost(prior, light, neighbors) * 0.5;
    float3 difference = abs(previous.rgb - residual);
    float delta = max(difference.x, max(difference.y, difference.z));
    float learned = HistoryWeight(saturate(float2(change / 0.08, delta / 0.04)));
    return lerp(residual, previous.rgb, TemporalBlend(learned, change, delta));
}
