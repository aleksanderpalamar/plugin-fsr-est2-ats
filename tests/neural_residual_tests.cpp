#include <algorithm>
#include <cmath>

using std::abs;
using std::max;
using std::min;
#include "../shaders/neural_inference.hlsl"

int main() {
    if (PredictResidual(0.0f, 0.0f, 0.0f) != 0.0f) return 1;
    const float bright = PredictResidual(0.1f, 0.1f, 0.0f);
    if (!(bright > 0.005f && bright <= 0.04f)) return 2;
    if (PredictResidual(-0.1f, 0.1f, 0.0f) != -bright) return 3;
    if (PredictResidual(0.0f, 0.2f, 0.4f) != 0.0f) return 4;
    for (int i = -100; i <= 100; ++i) {
        float value = PredictResidual(i / 100.0f, 1.0f, 0.5f);
        if (!std::isfinite(value) || std::abs(value) > 0.04f) return 5;
    }
    float correction = LocalResidual(0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f);
    if (!(correction > 0.005f)) return 6;
    if (LocalResidual(0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.0f) != 0.0f) return 7;
    if (LocalResidual(0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f) != correction * 0.5f) return 8;
    if (std::abs(bright - 0.02403406f) > 0.00001f) return 9;
    if (LocalResidual(0.5f, 0.2f, 0.8f, 0.5f, 0.5f, 1.0f) != 0.0f) return 10;
    return 0;
}
