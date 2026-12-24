#include "renderer/weather_log.hpp"

#include <iostream>
#include <string>

namespace {
int failures = 0;

void require(bool condition, const std::string& message) {
    if (condition) return;
    std::cerr << message << '\n';
    ++failures;
}
}

int main() {
    neuralfx::WeatherLog log;
    require(!log.observe({0.0f, 0.0f, 0.0f, 0.0f}), "empty state is not reported");
    auto first = log.observe({0.7f, 0.2f, 0.05f, 0.05f});
    require(first.has_value(), "first condition is reported");
    require(first && first->find("Weather condition: sunny") == 0, "report names the dominant condition");
    require(first && first->find("rain 0.05") != std::string::npos, "report lists every probability");
    require(!log.observe({0.6f, 0.3f, 0.05f, 0.05f}), "same condition is not reported again");
    require(!log.observe({0.45f, 0.48f, 0.05f, 0.02f}), "an undecided change is not reported");
    require(!log.observe({0.1f, 0.2f, 0.65f, 0.05f}), "a single reading of a new condition is not reported");
    require(!log.observe({0.6f, 0.3f, 0.05f, 0.05f}), "the reported condition returns");
    require(!log.observe({0.1f, 0.2f, 0.65f, 0.05f}), "an alternating reading is not reported");
    auto rain = log.observe({0.1f, 0.15f, 0.7f, 0.05f});
    require(rain && rain->find("Weather condition: rain") == 0, "a change seen in two readings in a row is reported");
    require(rain && rain->find("rain 0.70") != std::string::npos, "the report shows the latest reading");
    return failures == 0 ? 0 : 1;
}
