#include "photographic_curve.hlsl"

float3 AcesFitted(float3 color) {
    float3 numerator = color * (2.51 * color + 0.03);
    float3 denominator = color * (2.43 * color + 0.59) + 0.14;
    return saturate(numerator / denominator);
}

float3 ReserveHighlightHeadroom(float3 color) {
    static const float headroom_scale = 0.45;
    float mask = smoothstep(0.55, 1.0, Luminance(color));
    return color * (1.0 - headroom_scale * tone_strength * mask);
}

float3 ApplyFilmicTonemap(float3 color) {
    float mask = smoothstep(0.35, 0.90, Luminance(color));
    float3 adjusted = ReserveHighlightHeadroom(color);
    float3 mapped = AcesFitted(adjusted) / AcesFitted(float3(1.0, 1.0, 1.0));
    return lerp(adjusted, mapped, tone_strength * mask);
}

float3 ApplyPhotographicResponse(float3 color) {
    if (photographic_tone <= 0.0) return color;
    float3 encoded = saturate(LinearToSrgb(color));
    float y = Luminance(encoded);
    float mapped = PhotographicCurve(y, photographic_tone);
    float3 lifted = encoded + max(mapped - y, 0.0);
    float3 compressed = encoded * (min(mapped, y) / max(y, 0.00001));
    return SrgbToLinear(mapped >= y ? lifted : compressed);
}
