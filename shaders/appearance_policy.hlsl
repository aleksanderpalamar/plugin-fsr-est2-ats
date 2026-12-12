float TemporalBlend(float learned, float brightnessChange, float correctionChange) {
    if (brightnessChange >= 0.08f || correctionChange >= 0.04f) return 0.0f;
    return min(0.8f, max(0.0f, learned));
}
