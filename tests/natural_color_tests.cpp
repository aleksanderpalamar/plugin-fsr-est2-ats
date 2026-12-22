#include <algorithm>
#include <cmath>

using std::exp;
using std::max;
using std::min;
#include "../shaders/natural_saturation.hlsl"

int main() {
    for (float s : {0.0f, 0.2f, 0.45f})
        if (NaturalSaturation(s, 1.0f) != s) return 1;
    if (NaturalSaturation(1.0f, 1.0f) > 0.70f || NaturalSaturation(1.0f, 1.0f) < 0.60f) return 2;
    if (NaturalSaturation(0.9f, 0.0f) != 0.9f) return 3;
    float previous = 0.0f;
    for (int i = 1; i <= 1000; ++i) {
        float value = NaturalSaturation(i / 1000.0f, 1.0f);
        if (value <= previous) return 4;
        previous = value;
    }
    float slope = (NaturalSaturation(0.4505f, 1.0f) - NaturalSaturation(0.4495f, 1.0f)) / 0.001f;
    if (std::abs(slope - 1.0f) > 0.01f) return 5;
    float scale = ChromaScale(0.6f, 0.2f, 0.9f, 0.45f);
    float y = 0.6f;
    float top = y + scale * (0.9f - y);
    float bottom = y + scale * (0.2f - y);
    return std::abs((top - bottom) / top - 0.45f) < 1e-5f && scale > 0.0f && scale < 1.0f ? 0 : 6;
}
