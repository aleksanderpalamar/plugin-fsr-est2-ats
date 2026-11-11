#include "upscale/upscale_runtime.hpp"
#include "common/logger.hpp"
#include "config/config.hpp"
#include "dxgi/swapchain_access.hpp"
#include "temporal/scene_tracker.hpp"
#include "game/render_scale_runtime.hpp"
#include "upscale/device_ownership.hpp"
#include "upscale/provider_policy.hpp"
#include "upscale/quality_profile.hpp"
#include "upscale/upscale_stage.hpp"

#ifdef NEURALFX_HAS_FSR_DX12
#include "upscale/dx12/dx12_backend.hpp"
#endif

#include <memory>

namespace neuralfx::upscale {
namespace {
struct Runtime {
    bool tried = false;
    bool active = false;
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    std::unique_ptr<UpscalingBackend> backend;
    std::unique_ptr<UpscaleStage> stage;
    std::unique_ptr<game::RenderScaleRuntime> scale;
};

Runtime& runtime() noexcept {
    static Runtime instance;
    return instance;
}

std::unique_ptr<UpscalingBackend> make_backend(const SwapchainAccess& access) {
#ifdef NEURALFX_HAS_FSR_DX12
    return std::make_unique<Dx12Backend>(access.device.Get(), access.context.Get(), module_directory());
#else
    (void)access;
    log("Upscale: this build has no FSR backend");
    return nullptr;
#endif
}

void start(Runtime& state, const SwapchainAccess& access) {
    state.tried = true;
    auto config = load_config();
    auto requested = requested_mode(config.upscale_mode, config.upscale_quality);
    if (!requested) {
        game::restore_original_render_scale();
        return;
    }
    auto mode = *requested;
    state.backend = make_backend(access);
    if (!state.backend) return;
    state.stage = std::make_unique<UpscaleStage>(*state.backend, mode);
    if (FAILED(state.stage->initialize(access.device.Get(), module_directory() / L"NeuralFX" / L"shaders"))) {
        log("Upscale: the shaders could not be created");
        state.stage.reset();
        return;
    }
    if (!temporal::install_scene_hooks(access.context.Get())) {
        log("Upscale: the draw hooks are unavailable");
        state.stage.reset();
        return;
    }
    temporal::scene_tracker().attach(state.stage.get());
    temporal::scene_tracker().set_active(true);
    state.active = true;
    state.device = access.device;
    log(std::string("Upscale: enabled with the ") + profile_name(config.upscale_quality) + " profile in " +
        (mode == UpscaleMode::Strict ? "strict" : "auto") + " mode");
    if (select_provider(mode, state.backend->providers()).provider)
        state.scale = std::make_unique<game::RenderScaleRuntime>(config.upscale_quality);
    else
        log("Upscale: no FSR provider for this mode; the game's render scale is left unchanged");
}

void stop(Runtime& state) noexcept {
    if (state.stage) temporal::scene_tracker().detach(state.stage.get());
    state.stage.reset();
    state.backend.reset();
    temporal::scene_tracker().release_device_resources();
    state.device.Reset();
    state.active = false;
    state.tried = false;
}

void follow_device(Runtime& state, const SwapchainAccess& access) {
    if (device_ownership(state.device.Get(), access.device.Get()) != DeviceOwnership::Replaced) return;
    log("Upscale: the swapchain moved to a new device; rebuilding the upscaler");
    stop(state);
}
}

bool upscale_active() noexcept {
    return runtime().active;
}

void upscale_frame_end(IDXGISwapChain* swapchain) noexcept {
    try {
        auto& state = runtime();
        if (state.tried && !state.active) return;
        auto access = access_swapchain(swapchain);
        if (!access) return;
        follow_device(state, *access);
        if (!state.tried) start(state, *access);
        if (!state.active) return;
        state.stage->begin_frame();
        temporal::scene_tracker().start_frame(access->backbuffer.Get());
    } catch (...) {
        log("Upscale: frame start failed");
    }
}

void upscale_present(IDXGISwapChain* swapchain) noexcept {
    try {
        auto& state = runtime();
        if (!state.active) return;
        auto access = access_swapchain(swapchain);
        if (!access || device_ownership(state.device.Get(), access->device.Get()) != DeviceOwnership::Same) return;
        state.stage->observe(temporal::scene_tracker().finish_frame(access->context.Get()));
        if (auto sizes = state.stage->last_sizes(); sizes && state.scale) state.scale->observe(sizes->render, sizes->output);
    } catch (...) {
        log("Upscale: frame end failed");
    }
}
}
