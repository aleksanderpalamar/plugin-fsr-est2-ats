#include "renderer/renderer.hpp"
#include "common/logger.hpp"
#include "temporal/scene_tracker.hpp"

namespace neuralfx {
namespace {
const char* history_message(HistoryMotion source) noexcept {
    switch (source) {
    case HistoryMotion::Engine: return "NativeMotion engine input received";
    case HistoryMotion::Camera: return "Neural history follows the game camera motion";
    case HistoryMotion::None: return "NativeMotion unavailable; neural history bypassed";
    }
    return "";
}
}

void Renderer::report_history_motion(HistoryMotion source) {
    if (history_source_ == source) return;
    history_source_ = source;
    log(history_message(source));
}

ID3D11ShaderResourceView* Renderer::history_motion() {
    auto scene = camera_motion_ ? temporal::scene_tracker().peek() : std::nullopt;
    auto size = scene ? std::optional{scene->size} : std::nullopt;
    auto source = choose_history_motion(engine_motion_ != nullptr, size);
    if (source == HistoryMotion::Camera &&
        !camera_motion_->render(context_.Get(), scene->depth.Get(), scene->resolve.Get(), scene->size))
        source = HistoryMotion::None;
    report_history_motion(source);
    switch (source) {
    case HistoryMotion::Engine: return engine_motion_.Get();
    case HistoryMotion::Camera: return camera_motion_->targets().motion();
    case HistoryMotion::None: return nullptr;
    }
    return nullptr;
}
}
