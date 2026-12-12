#include "renderer/renderer.hpp"
#include "common/logger.hpp"

namespace neuralfx {
void Renderer::poll_hotkey() noexcept {
    bool down = (GetAsyncKeyState(VK_F10) & 0x8000) != 0;
    if (down && !key_down_) config_.enabled = !config_.enabled;
    key_down_ = down;
}

void Renderer::load_lut() {
    lut_.reset();
    if (config_.lut_path.empty()) return;
    auto path = module_directory() / L"NeuralFX" / config_.lut_path;
    if (FAILED(lut_.load(device_.Get(), path))) log("LUT unavailable: " + path.string());
}

void Renderer::poll_config() {
    if (config_.mode != TestMode::Photoreal && config_.mode != TestMode::Raytracing) return;
    auto now = std::chrono::steady_clock::now();
    if (now < next_config_poll_) return;
    next_config_poll_ = now + std::chrono::seconds(1);
    std::error_code error;
    auto modified = std::filesystem::last_write_time(
        module_directory() / L"NeuralFX" / L"neuralfx.ini", error);
    if (error || modified == config_write_) return;
    config_write_ = modified;
    appearance_.invalidate();
    if (nr_) nr_->invalidate();
    refresh_live_settings(config_, load_config());
    if (backend_ == Backend::BuiltIn) load_lut();
}
}
