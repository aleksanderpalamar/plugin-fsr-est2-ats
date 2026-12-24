#include "screenshots/steam_callback.hpp"

#include <algorithm>
#include <array>
#include <vector>

namespace {
using neuralfx::SteamCallback;
std::vector<SteamCallback*> callbacks;
bool hooked = false;
bool pending = false;
int writes = 0;
int library = 0;
int width = 0;
int height = 0;
std::array<int, 3> channels{};

class Screenshots {
public:
    virtual std::uint32_t WriteScreenshot(void* rgb, std::uint32_t size, int image_width, int image_height) {
        if (!rgb || size < 3 || size != image_width * image_height * 3u) return 0;
        auto* bytes = static_cast<std::uint8_t*>(rgb);
        for (std::size_t index = 0; index < channels.size(); ++index) channels[index] = bytes[index];
        width = image_width;
        height = image_height;
        return static_cast<std::uint32_t>(++writes);
    }
    virtual std::uint32_t AddScreenshotToLibrary(const char* file, const char*, int, int) {
        return file ? static_cast<std::uint32_t>(1000 + ++library) : 0;
    }
    virtual void TriggerScreenshot() { pending = true; }
    virtual void HookScreenshots(bool enable) { hooked = enable; }
    virtual bool SetLocation(std::uint32_t, const char*) { return false; }
    virtual bool TagUser(std::uint32_t, std::uint64_t) { return false; }
    virtual bool TagPublishedFile(std::uint32_t, std::uint64_t) { return false; }
    virtual bool IsScreenshotsHooked() { return hooked; }
};
Screenshots screenshots;
void dispatch(int id, void* data) {
    auto registered = callbacks;
    for (auto* callback : registered) {
        if (callback->callback != id || !callback->registered()) continue;
        callback->run(data);
    }
}
}

extern "C" {
__declspec(dllexport) int SteamAPI_GetHSteamUser() { return 1; }
__declspec(dllexport) int SteamAPI_GetHSteamPipe() { return 1; }
__declspec(dllexport) void* SteamAPI_SteamScreenshots_v003() { return &screenshots; }
__declspec(dllexport) void SteamAPI_RegisterCallback(SteamCallback* callback, int id) {
    callback->callback = id;
    callback->flags |= 1;
    if (std::find(callbacks.begin(), callbacks.end(), callback) != callbacks.end()) return;
    callbacks.push_back(callback);
}
__declspec(dllexport) void SteamAPI_UnregisterCallback(SteamCallback* callback) {
    callback->flags &= ~1;
    std::erase(callbacks, callback);
}
__declspec(dllexport) void SteamAPI_ISteamScreenshots_HookScreenshots(void* self, bool enable) {
    static_cast<Screenshots*>(self)->HookScreenshots(enable);
}
__declspec(dllexport) bool SteamAPI_ISteamScreenshots_IsScreenshotsHooked(void* self) {
    return static_cast<Screenshots*>(self)->IsScreenshotsHooked();
}
__declspec(dllexport) void SteamAPI_ISteamScreenshots_TriggerScreenshot(void* self) {
    static_cast<Screenshots*>(self)->TriggerScreenshot();
}
__declspec(dllexport) std::uint32_t SteamAPI_ISteamScreenshots_WriteScreenshot(
    void* self, void* rgb, std::uint32_t size, int image_width, int image_height) {
    return static_cast<Screenshots*>(self)->WriteScreenshot(rgb, size, image_width, image_height);
}
__declspec(dllexport) void SteamAPI_RunCallbacks() {
    if (!pending || !hooked) return;
    pending = false;
    dispatch(2302, nullptr);
}
__declspec(dllexport) void ScreenshotTest_Request() { pending = true; }
__declspec(dllexport) int ScreenshotTest_Writes() { return writes; }
__declspec(dllexport) int ScreenshotTest_Channel(int index) { return channels.at(index); }
__declspec(dllexport) int ScreenshotTest_Width() { return width; }
__declspec(dllexport) int ScreenshotTest_Height() { return height; }
__declspec(dllexport) std::uint32_t ScreenshotTest_GameWrite() {
    std::uint8_t original[3]{1, 2, 3};
    Screenshots* volatile game = &screenshots;
    return game->WriteScreenshot(original, 3, 1, 1);
}
__declspec(dllexport) std::uint32_t ScreenshotTest_GameLibrary() {
    Screenshots* volatile game = &screenshots;
    return game->AddScreenshotToLibrary("C:/game/screenshot.png", nullptr, 1, 1);
}
__declspec(dllexport) int ScreenshotTest_Library() { return library; }
}
