#include "renderer/weather_log.hpp"

#include <algorithm>
#include <cstdio>

namespace neuralfx {
namespace {
constexpr std::array<const char*, 4> condition_names{"sunny", "overcast", "rain", "night"};
constexpr float decided = 0.5f;

std::string describe(const std::array<float, 4>& condition, std::size_t dominant) {
    std::string line = std::string("Weather condition: ") + condition_names[dominant] + " (";
    for (std::size_t index = 0; index < condition.size(); ++index) {
        char value[32];
        std::snprintf(value, sizeof(value), "%s%s %.2f", index ? ", " : "", condition_names[index],
            static_cast<double>(condition[index]));
        line += value;
    }
    return line + ")";
}
}

std::optional<std::string> WeatherLog::observe(const std::array<float, 4>& condition) {
    auto strongest = std::max_element(condition.begin(), condition.end());
    if (*strongest < decided) return std::nullopt;
    auto dominant = static_cast<std::size_t>(strongest - condition.begin());
    if (reported_ == dominant) {
        candidate_.reset();
        return std::nullopt;
    }
    if (reported_ && candidate_ != dominant) {
        candidate_ = dominant;
        return std::nullopt;
    }
    candidate_.reset();
    reported_ = dominant;
    return describe(condition, dominant);
}
}
