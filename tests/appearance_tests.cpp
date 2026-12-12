#include <algorithm>
using std::min;
using std::max;
#include "../shaders/appearance_policy.hlsl"
#include "config/config.hpp"
#include <sstream>

int main() {
    std::istringstream input("appearance_strength=0.35\nneural_strength=0.75\n");
    auto settings = neuralfx::parse_config(input).photoreal;
    if (settings.appearance_strength != 0.35f) return 1;
    if (settings.neural_strength != 0.75f) return 2;
    std::istringstream invalid("appearance_strength=nan\n");
    if (neuralfx::parse_config(invalid).photoreal.appearance_strength != 0.0f) return 3;
    std::istringstream upper("appearance_strength=2\n");
    if (neuralfx::parse_config(upper).photoreal.appearance_strength != 1.0f) return 4;
    if (TemporalBlend(0.6f, 0.001f, 0.001f) != 0.6f) return 5;
    if (TemporalBlend(1.0f, 0.2f, 0.0f) != 0.0f) return 6;
    if (TemporalBlend(1.0f, 0.0f, 0.1f) != 0.0f) return 7;
    if (TemporalBlend(-0.2f, 0.0f, 0.0f) != 0.0f) return 8;
    return 0;
}
