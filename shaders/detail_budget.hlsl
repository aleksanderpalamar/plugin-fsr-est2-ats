static const float detail_budget = 0.35;

float BudgetedDetail(float light, float north, float south, float east, float west, float added) {
    float local = abs(light - (north + south + east + west) * 0.25);
    float upper = max(max(light, max(north, south)), max(east, west));
    float lower = min(min(light, min(north, south)), min(east, west));
    float limited = clamp(added, -detail_budget * local, detail_budget * local);
    return clamp(light + limited, lower, upper) - light;
}
