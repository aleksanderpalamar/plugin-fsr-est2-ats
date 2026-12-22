static const uint2 weather_grid = uint2(64, 36);
static const float weather_ground_slope = 0.8;
static const float weather_highlight_ratio = 3.0;
static const float weather_highlight_saturation = 0.3;
static const float weather_cell_world = 0.0;
static const float weather_cell_sky = 1.0;
static const float weather_cell_ground = 2.0;
static const float3 weather_luma = float3(0.2126, 0.7152, 0.0722);

float WeatherLuma(float3 rgb) {
    return dot(rgb, weather_luma);
}

float WeatherSaturation(float3 rgb) {
    float brightest = max(rgb.r, max(rgb.g, rgb.b));
    return (brightest - min(rgb.r, min(rgb.g, rgb.b))) / max(brightest, 1e-3);
}

float WeatherBlue(float3 rgb) {
    return (rgb.b - rgb.r) / max(max(rgb.r, max(rgb.g, rgb.b)), 1e-3);
}

float WeatherLogLuma(float value) {
    return log2(value + 1e-3) / 10.0;
}

int2 WeatherCellPixel(int2 cell, float2 frame_size) {
    return int2(floor((float2(cell) + 0.5) * frame_size / float2(weather_grid)));
}
