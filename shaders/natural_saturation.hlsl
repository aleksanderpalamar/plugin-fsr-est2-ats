static const float natural_knee = 0.45;
static const float natural_limit = 0.70;

float NaturalSaturation(float saturation, float strength) {
    if (saturation <= natural_knee) return saturation;
    float width = natural_limit - natural_knee;
    float compressed = natural_knee + width * (1.0 - exp(-(saturation - natural_knee) / width));
    return saturation + (compressed - saturation) * strength;
}

float ChromaScale(float light, float lowest, float highest, float target) {
    float spread = highest - lowest;
    float denominator = spread - target * (highest - light);
    return denominator > 0.00001f ? min(target * light / denominator, 1.0f) : 1.0f;
}
