#include "screenshots/game_screenshot_hook.hpp"
#include "screenshots/plugin_screenshot_write.hpp"

#include <windows.h>
#include <atomic>
#include <bit>
#include <cstdint>

namespace neuralfx {
namespace {
using WriteScreenshot = std::uint32_t (*)(void*, void*, std::uint32_t, int, int);
using AddScreenshotToLibrary = std::uint32_t (*)(void*, const char*, const char*, int, int);
constexpr std::size_t write_slot = 0;
constexpr std::size_t library_slot = 1;

std::atomic<WriteScreenshot> original_write{nullptr};
std::atomic<AddScreenshotToLibrary> original_library{nullptr};
std::atomic<GameScreenshotClaims*> active_claims{nullptr};

bool claimed() noexcept {
    if (plugin_screenshot_writing()) return false;
    auto* claims = active_claims.load();
    return claims && claims->claim();
}

std::uint32_t write_screenshot(void* self, void* rgb, std::uint32_t size, int width, int height) {
    if (claimed()) return 0;
    return original_write.load()(self, rgb, size, width, height);
}

std::uint32_t add_screenshot(void* self, const char* file, const char* thumbnail, int width, int height) {
    if (claimed()) return 0;
    return original_library.load()(self, file, thumbnail, width, height);
}

bool replace(void** table, std::size_t slot, void* hook) noexcept {
    DWORD protection = 0;
    if (!VirtualProtect(table + slot, sizeof(void*), PAGE_READWRITE, &protection)) return false;
    InterlockedExchangePointer(table + slot, hook);
    DWORD unused = 0;
    VirtualProtect(table + slot, sizeof(void*), protection, &unused);
    return true;
}

bool hooked(void** table) noexcept {
    return table[write_slot] == std::bit_cast<void*>(&write_screenshot);
}
}

GameScreenshotHook install_game_screenshot_hook(void* screenshots, GameScreenshotClaims& claims) noexcept {
    if (!screenshots) return GameScreenshotHook::Unavailable;
    auto** table = *static_cast<void***>(screenshots);
    if (!table || !table[write_slot] || !table[library_slot]) return GameScreenshotHook::Unavailable;
    active_claims.store(&claims);
    if (hooked(table)) return GameScreenshotHook::Installed;
    original_write.store(std::bit_cast<WriteScreenshot>(table[write_slot]));
    original_library.store(std::bit_cast<AddScreenshotToLibrary>(table[library_slot]));
    if (!replace(table, library_slot, std::bit_cast<void*>(&add_screenshot))) return GameScreenshotHook::Failed;
    if (replace(table, write_slot, std::bit_cast<void*>(&write_screenshot))) return GameScreenshotHook::Installed;
    replace(table, library_slot, std::bit_cast<void*>(original_library.load()));
    return GameScreenshotHook::Failed;
}
}
