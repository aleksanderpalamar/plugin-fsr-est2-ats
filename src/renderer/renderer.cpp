#include "renderer/engine_motion.hpp"
#include "renderer/renderer.hpp"
#include "renderer/context_state.hpp"
#include "renderer/photoreal_constants.hpp"
#include "renderer/capture_policy.hpp"
#include "dxgi/depth_capture.hpp"
#include "temporal/scene_tracker.hpp"
#include "common/logger.hpp"

#include <windows.h>
#include <chrono>
#include <string>
#include <system_error>

namespace neuralfx {
Renderer& Renderer::instance() noexcept {
    static Renderer renderer;
    return renderer;
}

FrameStatus Renderer::present(IDXGISwapChain* swapchain) {
    std::unique_lock lock(mutex_, std::try_to_lock);
    if (!lock.owns_lock() || !swapchain) return FrameStatus::Skipped;
    if (active_swapchain_ != swapchain) {
        reset_unlocked();
        active_swapchain_ = swapchain;
    }
    if (!initialized_ && !failed_) ensure_initialized(swapchain);
    engine_motion_ = consume_engine_motion(resources_.backbuffer());
    if (initialized_) poll_config();
    poll_hotkey();
    DepthCapture::instance().set_active(backend_ == Backend::BuiltIn && captures_depth(initialized_, config_));
    if (!config_.enabled) {
        appearance_.invalidate();
        if (nr_) nr_->invalidate();
    }
    if (!config_.enabled || config_.mode == TestMode::Hook) return FrameStatus::Original;
    if (!initialized_) return FrameStatus::Failed;
    profiler_.poll(context_.Get());
    profiler_.begin(context_.Get());
    ContextState previous(context_.Get());
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> current_depth;
    if (backend_ == Backend::BuiltIn && config_.mode == TestMode::Raytracing)
        context_->OMGetRenderTargets(0, nullptr, &current_depth);
    context_->OMSetRenderTargets(0, nullptr, nullptr);
    if (current_depth) DepthCapture::instance().capture(context_.Get(), current_depth.Get());
    if (backend_ != Backend::BuiltIn) {
        auto status = render_nr();
        profiler_.end(context_.Get());
        return status;
    }
    context_->CopyResource(resources_.copy(), resources_.backbuffer());
    if (config_.mode == TestMode::Copy) {
        context_->CopyResource(resources_.backbuffer(), resources_.copy());
        profiler_.end(context_.Get());
        return FrameStatus::Processed;
    }
    if (config_.mode == TestMode::Photoreal || config_.mode == TestMode::Raytracing) {
        render_processed();
    } else {
        PhotorealConstants parameters{};
        parameters.rcas_strength = config_.sharpness;
        context_->UpdateSubresource(constants_.Get(), 0, nullptr, &parameters, 0, 0);
        draw(config_.mode == TestMode::Rcas ? rcas_pixel_.Get() : copy_pixel_.Get(),
            resources_.input(), resources_.output());
    }
    profiler_.end(context_.Get());
    return FrameStatus::Processed;
}

void Renderer::reset(IDXGISwapChain* swapchain) noexcept {
    std::lock_guard lock(mutex_);
    if (!resets_active_capture(active_swapchain_, swapchain)) return;
    reset_unlocked();
}

void Renderer::reset_unlocked() noexcept {
    nr_.reset();
    backend_ = Backend::BuiltIn;
    linear_copy_pixel_.Reset();
    resources_.reset();
    profiler_.reset();
    constants_.Reset();
    sampler_.Reset();
    neural_residual_.Reset();
    lut_.reset();
    finish_pixel_.Reset();
    photoreal_pixel_.Reset();
    rcas_pixel_.Reset();
    srgb_copy_pixel_.Reset();
    copy_pixel_.Reset();
    vertex_.Reset();
    screen_space_.reset();
    engine_motion_.Reset();
    camera_motion_.reset();
    history_source_.reset();
    appearance_.reset();
    DepthCapture::instance().reset();
    context_.Reset();
    device_.Reset();
    initialized_ = false;
    failed_ = false;
    active_swapchain_ = nullptr;
    frame_index_ = 0.0f;
    config_write_ = {};
    next_config_poll_ = {};
}

void Renderer::set_neural_residual(ID3D11ShaderResourceView* resource) noexcept {
    std::lock_guard lock(mutex_);
    if (!resource) {
        neural_residual_.Reset();
        return;
    }
    Microsoft::WRL::ComPtr<ID3D11Device> owner;
    resource->GetDevice(&owner);
    if (owner.Get() != device_.Get()) return;
    neural_residual_ = resource;
}

void Renderer::ensure_initialized(IDXGISwapChain* swapchain) {
    config_ = load_config();
    std::error_code error;
    config_write_ = std::filesystem::last_write_time(
        module_directory() / L"NeuralFX" / L"neuralfx.ini", error);
    HRESULT result = initialize(swapchain);
    failed_ = FAILED(result);
    initialized_ = !failed_;
    if (initialized_ && backend_ == Backend::BuiltIn && config_.mode == TestMode::Raytracing) {
        DepthCapture::instance().configure(device_.Get(), resources_.width(), resources_.height());
        DepthCapture::instance().set_scene_depth([] { return temporal::scene_tracker().scene_depth(); });
    }
    if (failed_) log("Renderer initialization failed: " + std::to_string(static_cast<unsigned long>(result)));
}

HRESULT Renderer::initialize(IDXGISwapChain* swapchain) {
    HRESULT result = swapchain->GetDevice(IID_PPV_ARGS(&device_));
    if (FAILED(result)) return result;
    device_->GetImmediateContext(&context_);
    if (!context_) return E_FAIL;
    bool photoreal = config_.mode == TestMode::Photoreal || config_.mode == TestMode::Raytracing;
    if (photoreal) {
        auto directory = module_directory() / L"NeuralFX" / L"RDNA2";
        std::error_code error;
        if (std::filesystem::is_directory(directory, error)) backend_ = Backend::Rdna2;
    }
    const bool built_in = backend_ == Backend::BuiltIn;
    result = resources_.initialize(device_.Get(), swapchain, built_in && photoreal,
        built_in && config_.mode == TestMode::Raytracing);
    if (FAILED(result)) return result;
    result = compile_shaders();
    if (FAILED(result)) return result;
    D3D11_BUFFER_DESC description{};
    description.ByteWidth = sizeof(PhotorealConstants);
    description.Usage = D3D11_USAGE_DEFAULT;
    description.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    result = device_->CreateBuffer(&description, nullptr, &constants_);
    if (FAILED(result)) return result;
    if (backend_ == Backend::BuiltIn && config_.mode == TestMode::Raytracing) {
        result = screen_space_.initialize(device_.Get(), module_directory() / L"NeuralFX" / L"shaders");
        if (FAILED(result)) return result;
    }
    result = built_in && photoreal ? initialize_photoreal() : S_OK;
    if (FAILED(result)) return result;
    if (FAILED(profiler_.initialize(device_.Get()))) log("GPU timing unavailable");
    log("D3D11 renderer ready: " + std::to_string(resources_.width()) + "x" + std::to_string(resources_.height()));
    log("UI isolation unavailable; post-processing affects HUD");
    return S_OK;
}

HRESULT Renderer::initialize_photoreal() {
    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    HRESULT result = device_->CreateSamplerState(&sampler, &sampler_);
    if (FAILED(result)) return result;
    load_lut();
    camera_motion_ = std::make_unique<CameraMotionSource>();
    if (FAILED(camera_motion_->initialize(device_.Get(), module_directory() / L"NeuralFX" / L"shaders"))) {
        camera_motion_.reset();
        log("Camera motion unavailable; neural history needs engine motion");
    }
    return S_OK;
}
}
