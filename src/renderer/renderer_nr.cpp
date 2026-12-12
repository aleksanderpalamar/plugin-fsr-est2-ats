#include "renderer/renderer.hpp"
#include "common/logger.hpp"

namespace neuralfx {
FrameStatus Renderer::render_nr() {
    const auto strength = config_.photoreal.neural_strength;
    if (strength <= 0) {
        if (nr_) nr_->invalidate();
        return FrameStatus::Original;
    }
    if (backend_ == Backend::Failed) return FrameStatus::Failed;
    if (!nr_) {
        const auto path = module_directory() / L"NeuralFX" / L"RDNA2" / L"Rdna2NrRuntime.dll";
        nr_ = nr::open_session(path, device_.Get(), context_.Get(), resources_.backbuffer());
        if (!nr_) {
            backend_ = Backend::Failed;
            log("NR: failed to open RDNA2 session, preserving original frame");
            return FrameStatus::Failed;
        }
        log("NR: RDNA2 session opened, model loading asynchronously");
    }
    auto* result = nr_->render(resources_.backbuffer(), engine_motion_.Get(), strength);
    if (!result) {
        backend_ = Backend::Failed;
        log("NR: dispatch failed, preserving original frame");
        return FrameStatus::Failed;
    }
    auto* shader = resources_.needs_srgb_conversion() ? copy_pixel_.Get() : linear_copy_pixel_.Get();
    draw(shader, result, resources_.output());
    return FrameStatus::Processed;
}
}
