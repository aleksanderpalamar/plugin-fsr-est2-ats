#pragma once

#include "config/config.hpp"
#include "renderer/resource_manager.hpp"
#include "renderer/gpu_profiler.hpp"
#include "renderer/lut_resource.hpp"
#include "renderer/frame_status.hpp"
#include "renderer/screen_space_pass.hpp"
#include "renderer/appearance_pass.hpp"
#include "renderer/camera_motion_source.hpp"
#include "renderer/history_motion.hpp"
#include "nr/session.hpp"
#include "dataset/dataset_recorder.hpp"

#include <d3d11.h>
#include <dxgi.h>
#include <chrono>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <wrl/client.h>

namespace neuralfx {
class Renderer {
public:
    static Renderer& instance() noexcept;
    FrameStatus present(IDXGISwapChain* swapchain);
    void reset(IDXGISwapChain* swapchain) noexcept;
    void set_neural_residual(ID3D11ShaderResourceView* resource) noexcept;

private:
    HRESULT initialize(IDXGISwapChain* swapchain);
    HRESULT initialize_photoreal();
    void ensure_initialized(IDXGISwapChain* swapchain);
    void reset_unlocked() noexcept;
    HRESULT compile_shaders();
    void draw(ID3D11PixelShader* pixel, ID3D11ShaderResourceView* input,
        ID3D11RenderTargetView* output, ID3D11ShaderResourceView* neural = nullptr,
        ID3D11ShaderResourceView* lut = nullptr, ID3D11Buffer* parameters = nullptr);
    void render_processed();
    FrameStatus render_nr();
    void render_photoreal(ID3D11ShaderResourceView* input, ColorEncoding encoding,
        ID3D11ShaderResourceView* depth = nullptr);
    bool render_screen_space(ID3D11ShaderResourceView* depth);
    ID3D11ShaderResourceView* history_motion();
    void report_history_motion(HistoryMotion source);
    void record_dataset(ID3D11ShaderResourceView* depth);
    ColorEncoding input_encoding() const noexcept;
    void poll_hotkey() noexcept;
    void poll_config();
    void load_lut();

    enum class Backend { BuiltIn, Rdna2, Failed };
    Backend backend_ = Backend::BuiltIn;
    std::unique_ptr<nr::Session> nr_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> linear_copy_pixel_;
    std::mutex mutex_;
    IDXGISwapChain* active_swapchain_ = nullptr;
    bool initialized_ = false;
    bool failed_ = false;
    bool key_down_ = false;
    Config config_;
    RenderResourceManager resources_;
    GpuProfiler profiler_;
    ScreenSpacePass screen_space_;
    AppearancePass appearance_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> engine_motion_;
    std::unique_ptr<CameraMotionSource> camera_motion_;
    std::optional<HistoryMotion> history_source_;
    std::unique_ptr<dataset::Recorder> recorder_;
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> copy_pixel_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> srgb_copy_pixel_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> rcas_pixel_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> photoreal_pixel_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> finish_pixel_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> constants_;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> neural_residual_;
    LutResource lut_;
    float frame_index_ = 0.0f;
    std::filesystem::file_time_type config_write_{};
    std::chrono::steady_clock::time_point next_config_poll_{};
};
}
