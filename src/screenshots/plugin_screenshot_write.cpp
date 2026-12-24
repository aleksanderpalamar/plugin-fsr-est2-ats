#include "screenshots/plugin_screenshot_write.hpp"

namespace neuralfx {
namespace {
thread_local bool writing = false;
}

PluginScreenshotWrite::PluginScreenshotWrite() noexcept { writing = true; }
PluginScreenshotWrite::~PluginScreenshotWrite() { writing = false; }
bool plugin_screenshot_writing() noexcept { return writing; }
}
