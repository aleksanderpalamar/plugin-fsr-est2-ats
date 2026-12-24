#ifndef RAYTRACING_SCREEN_HLSL
#define RAYTRACING_SCREEN_HLSL

static const float3 linear_luma = float3(0.2126, 0.7152, 0.0722);
static const float full_turn = 6.28318531;

bool InsideUv(float2 uv) {
    return all(uv >= 0.0) && all(uv <= 1.0);
}

#endif
