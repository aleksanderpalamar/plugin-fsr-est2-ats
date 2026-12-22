#pragma once

#include <array>
#include <optional>
#include <string>

namespace neuralfx {
class WeatherLog {
public:
    std::optional<std::string> observe(const std::array<float, 4>& condition);

private:
    std::optional<std::size_t> reported_;
    std::optional<std::size_t> candidate_;
};
}
