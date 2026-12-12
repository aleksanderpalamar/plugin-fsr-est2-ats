#include "neural_model.hlsl"

float LocalResidual(float center, float north, float south, float east, float west, float strength) {
    float detail = center - (north + south + east + west) * 0.25f;
    float activity = (abs(center - north) + abs(center - south)
        + abs(center - east) + abs(center - west)) * 0.25f;
    float gradient = abs(north - south) + abs(east - west);
    return strength * PredictResidual(detail, activity, gradient);
}
