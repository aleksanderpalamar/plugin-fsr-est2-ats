static const float photographic_floor = 0.06;
static const float photographic_toe_end = 0.25;
static const float photographic_knee = 0.70;
static const float photographic_white = 0.85;

float PhotographicToe(float y) {
    float distance = max(1.0 - y / photographic_toe_end, 0.0);
    return y + photographic_floor * distance * distance;
}

float PhotographicShoulder(float y) {
    if (y <= photographic_knee) return y;
    float width = photographic_white - photographic_knee;
    return photographic_knee + width * (1.0 - exp(-(y - photographic_knee) / width));
}

float PhotographicCurve(float y, float strength) {
    float response = PhotographicShoulder(PhotographicToe(y));
    return y + (response - y) * strength;
}
