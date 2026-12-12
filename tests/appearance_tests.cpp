#include <fstream>
#include <algorithm>
using std::min;
using std::max;
#include "../shaders/appearance_policy.hlsl"
#include "config/config.hpp"
#include <sstream>

int main() {
    std::istringstream input("neural_strength=0.75\nappearance_strength=0.35\n");
    auto settings = neuralfx::parse_config(input).photoreal;
    if (settings.neural_strength != 0.75f) return 2;
    std::istringstream invalid("neural_strength=nan\n");
    if (neuralfx::parse_config(invalid).photoreal.neural_strength != 0.0f) return 3;
    std::istringstream upper("neural_strength=2\n");
    if (neuralfx::parse_config(upper).photoreal.neural_strength != 1.0f) return 4;
    if (TemporalBlend(0.6f, 0.001f, 0.001f) != 0.6f) return 5;
    if (TemporalBlend(1.0f, 0.2f, 0.0f) != 0.0f) return 6;
    if (TemporalBlend(1.0f, 0.0f, 0.1f) != 0.0f) return 7;
    if (TemporalBlend(-0.2f, 0.0f, 0.0f) != 0.0f) return 8;
    std::ifstream file(NEURALFX_DEFAULT_INI);
    if (!file) return 9;
    auto defaults = neuralfx::parse_config(file);
    if (defaults.photoreal.neural_strength != 0.5f || !defaults.enabled
        || defaults.mode != neuralfx::TestMode::Raytracing) return 10;
    return 0;
}
