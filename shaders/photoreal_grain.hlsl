float Noise(float2 position) {
    float2 seed = position + frame_index * float2(0.75487766, 0.56984029);
    return frac(52.9829189 * frac(dot(seed, float2(0.06711056, 0.00583715))));
}

float4 BudgetedRcas(int2 position) {
    uint width;
    uint height;
    source_texture.GetDimensions(width, height);
    int2 limit = int2(width - 1, height - 1);
    float4 center = source_texture.Load(int3(position, 0));
    float4 resolved = ResolveRcas(position, rcas_strength);
    float light = Luminance(center.rgb);
    float added = Luminance(resolved.rgb) - light;
    float shift = BudgetedDetail(light, Luminance(LoadRcasRgb(position + int2(0, -1), limit)),
        Luminance(LoadRcasRgb(position + int2(0, 1), limit)), Luminance(LoadRcasRgb(position + int2(1, 0), limit)),
        Luminance(LoadRcasRgb(position + int2(-1, 0), limit)), added);
    return float4(saturate(resolved.rgb + (shift - added)), resolved.a);
}

float4 FinishMain(PixelInput input) : SV_Target {
    int2 position = int2(input.position.xy);
    float4 source = BudgetedRcas(position);
    float noise = Noise(input.position.xy) - 0.5;
    float dither = noise / 255.0;
    float3 color = saturate(source.rgb + noise * grain_strength + dither);
    if (srgb_target != 0) color = SrgbToLinear(color);
    return float4(color, source.a);
}
