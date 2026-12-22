static const uint sky_samples = 8;
static const float3 sky_luma = float3(0.2126, 0.7152, 0.0722);

float3 SkyTint() {
    float3 total = 0.0;
    uint found = 0;
    [unroll]
    for (uint index = 0; index < sky_samples; ++index) {
        float2 uv = float2((float(index) + 0.5) / float(sky_samples), (index & 1) != 0 ? 0.06 : 0.18);
        int2 pixel = ClampPixel(int2(uv * size));
        if (!IsBackground(DeviceDepthAt(pixel))) continue;
        total += SceneColorAt(pixel);
        ++found;
    }
    if (found == 0) return 1.0;
    float3 sky = total / float(found);
    return clamp(sky / max(dot(sky, sky_luma), 0.0001), 0.5, 1.6);
}
