#include "neural_model.hlsl"

float WithinNeighbors(float center, float north, float south, float east, float west, float residual) {
    float upper = max(max(center, max(north, south)), max(east, west));
    float lower = min(min(center, min(north, south)), min(east, west));
    return min(max(center + residual, lower), upper) - center;
}

float LocalResidual(float center, float north, float south, float east, float west, float strength) {
    float detail = center - (north + south + east + west) * 0.25f;
    float activity = (abs(center - north) + abs(center - south)
        + abs(center - east) + abs(center - west)) * 0.25f;
    float gradient = abs(north - south) + abs(east - west);
    float residual = WithinNeighbors(center, north, south, east, west,
        PredictResidual(detail, activity, gradient));
    return strength * residual;
}
