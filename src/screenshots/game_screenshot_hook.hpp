#pragma once

#include "screenshots/interfaces.hpp"

namespace neuralfx {
enum class GameScreenshotHook { Installed, Unavailable, Failed };

GameScreenshotHook install_game_screenshot_hook(void* screenshots, GameScreenshotClaims& claims) noexcept;
}
