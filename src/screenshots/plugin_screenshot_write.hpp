#pragma once

namespace neuralfx {
class PluginScreenshotWrite {
public:
    PluginScreenshotWrite() noexcept;
    ~PluginScreenshotWrite();
    PluginScreenshotWrite(const PluginScreenshotWrite&) = delete;
    PluginScreenshotWrite& operator=(const PluginScreenshotWrite&) = delete;
};

bool plugin_screenshot_writing() noexcept;
}
