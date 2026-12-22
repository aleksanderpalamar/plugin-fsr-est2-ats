#include <algorithm>
#include <cmath>

using std::exp;
using std::max;
using std::min;
#include "../shaders/photographic_curve.hlsl"

namespace {
bool near(float actual, float expected, float tolerance) {
    return std::abs(actual - expected) <= tolerance;
}
}

int main() {
    if (!near(PhotographicCurve(0.0f, 1.0f), 0.06f, 1e-6f)) return 1;
    float white = PhotographicCurve(1.0f, 1.0f);
    if (white < 0.80f || white > 0.85f) return 2;
    if (PhotographicCurve(4.0f, 1.0f) > 0.85f) return 3;
    for (float y : {0.0f, 0.1f, 0.3f, 0.5f, 0.8f, 1.0f})
        if (PhotographicCurve(y, 0.0f) != y) return 4;
    for (float y : {0.3f, 0.45f, 0.6f})
        if (!near(PhotographicCurve(y, 1.0f), y, 1e-6f)) return 5;
    float previous = PhotographicCurve(0.0f, 1.0f);
    float steepest = 0.0f;
    for (int i = 1; i <= 1500; ++i) {
        float y = i / 1000.0f;
        float value = PhotographicCurve(y, 1.0f);
        if (value <= previous) return 6;
        steepest = max(steepest, std::abs((value - previous) * 1000.0f - 1.0f));
        previous = value;
    }
    for (float y : {0.249f, 0.251f, 0.699f, 0.701f}) {
        float slope = (PhotographicCurve(y + 0.0005f, 1.0f) - PhotographicCurve(y - 0.0005f, 1.0f)) / 0.001f;
        if (!near(slope, 1.0f, 0.01f)) return 7;
    }
    if (!near(PhotographicCurve(0.0f, 0.5f), 0.03f, 1e-6f)) return 8;
    return steepest < 1.0f ? 0 : 9;
}
