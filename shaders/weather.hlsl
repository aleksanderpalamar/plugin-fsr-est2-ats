#include "raytracing_common.hlsl"
#include "raytracing_normals.hlsl"
#include "weather_features.hlsl"
#include "weather_weights.hlsl"

Texture2D<float4> weather_cells : register(t2);
Texture2D<float4> weather_previous : register(t3);

static const float weather_blend = 0.002;

struct WeatherTotals {
    float sky;
    float sky_luma;
    float sky_saturation;
    float sky_blue;
    float3 sky_color;
    float world;
    float world_luma;
    float ground;
    float ground_luma;
};

float4 WeatherCellsMain(PixelInput input) : SV_Target {
    int2 pixel = WeatherCellPixel(int2(input.position.xy), size);
    float3 rgb = SceneColorAt(pixel);
    float device_depth = DeviceDepthAt(pixel);
    if (IsBackground(device_depth)) return float4(rgb, weather_cell_sky);
    float3 position = ViewPosition(PixelUv(pixel), LinearDepth(device_depth));
    bool ground = ViewNormal(pixel, position).y > weather_ground_slope;
    return float4(rgb, ground ? weather_cell_ground : weather_cell_world);
}

WeatherTotals SumCells() {
    WeatherTotals totals = (WeatherTotals)0;
    [loop]
    for (uint y = 0; y < weather_grid.y; ++y) {
        [loop]
        for (uint x = 0; x < weather_grid.x; ++x) {
            float4 cell = weather_cells.Load(int3(x, y, 0));
            float luma = WeatherLuma(cell.rgb);
            bool sky = cell.a == weather_cell_sky;
            bool ground = cell.a == weather_cell_ground;
            totals.sky += sky;
            totals.sky_luma += sky ? luma : 0.0;
            totals.sky_saturation += sky ? WeatherSaturation(cell.rgb) : 0.0;
            totals.sky_blue += sky ? WeatherBlue(cell.rgb) : 0.0;
            totals.sky_color += sky ? cell.rgb : 0.0;
            totals.world += sky ? 0.0 : 1.0;
            totals.world_luma += sky ? 0.0 : luma;
            totals.ground += ground;
            totals.ground_luma += ground ? luma : 0.0;
        }
    }
    return totals;
}

float SafeMean(float sum, float count) {
    return count > 0.0 ? sum / count : 0.0;
}

float3 SpreadFeatures(float world_mean, float ground_mean) {
    float variance = 0.0;
    float bright = 0.0;
    float highlights = 0.0;
    float bright_threshold = max(0.6, 4.0 * world_mean);
    [loop]
    for (uint y = 0; y < weather_grid.y; ++y) {
        [loop]
        for (uint x = 0; x < weather_grid.x; ++x) {
            float4 cell = weather_cells.Load(int3(x, y, 0));
            float luma = WeatherLuma(cell.rgb);
            bool ground = cell.a == weather_cell_ground;
            float difference = luma - ground_mean;
            variance += ground ? difference * difference : 0.0;
            bright += cell.a != weather_cell_sky && luma > bright_threshold;
            highlights += ground && luma > weather_highlight_ratio * ground_mean
                && WeatherSaturation(cell.rgb) < weather_highlight_saturation;
        }
    }
    return float3(variance, bright, highlights);
}

float4 Softmax(float4 logits) {
    float4 shifted = exp(logits - max(max(logits.x, logits.y), max(logits.z, logits.w)));
    return shifted / dot(shifted, 1.0);
}

float4 CurrentCondition(WeatherTotals totals) {
    float cells = float(weather_grid.x * weather_grid.y);
    float world_mean = SafeMean(totals.world_luma, totals.world);
    float ground_mean = SafeMean(totals.ground_luma, totals.ground);
    float3 spread = SpreadFeatures(world_mean, ground_mean);
    float contrast = totals.ground > 0.0 ? sqrt(spread.x / totals.ground) / (ground_mean + 1e-3) : 0.0;
    float4 sky = float4(totals.sky / cells, WeatherLogLuma(SafeMean(totals.sky_luma, totals.sky)),
        SafeMean(totals.sky_saturation, totals.sky), SafeMean(totals.sky_blue, totals.sky));
    float4 scene = float4(WeatherLogLuma(world_mean), contrast, spread.y / max(totals.world, 1.0),
        SafeMean(spread.z, totals.ground));
    return Softmax(WeatherLogits(sky, scene));
}

float4 WeatherStateMain(PixelInput input) : SV_Target {
    WeatherTotals totals = SumCells();
    bool condition_texel = input.position.x < 1.0;
    float4 previous = weather_previous.Load(int3(condition_texel ? 0 : 1, 0, 0));
    bool history = dot(weather_previous.Load(int3(0, 0, 0)), 1.0) > 0.5;
    if (condition_texel) {
        float4 current = CurrentCondition(totals);
        return history ? lerp(previous, current, weather_blend) : current;
    }
    if (totals.sky <= 0.0) return previous;
    float4 current = float4(totals.sky_color / totals.sky, 1.0);
    return history && previous.a > 0.5 ? lerp(previous, current, weather_blend) : current;
}
