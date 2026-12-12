#include "dxgi/swapchain_access.hpp"
#include "temporal/scene_tracker.hpp"
#include "diagnostics/native_motion_probe.hpp"
#include "common/logger.hpp"

#include <array>
#include <string>
#include <mutex>

namespace neuralfx::diagnostics {
namespace {
using Microsoft::WRL::ComPtr;

std::string debug_name(ID3D11DeviceChild* resource) {
    constexpr GUID name_id{0x429b8c22, 0x9188, 0x4b0c, {0x87, 0x42, 0xac, 0xb0, 0xbf, 0x85, 0xc2, 0x00}};
    char buffer[256]{};
    UINT length = sizeof(buffer);
    if (FAILED(resource->GetPrivateData(name_id, &length, buffer))) return "(unnamed)";
    std::string name(buffer, length);
    for (auto& c : name) if (c < ' ') c = ' ';
    return name;
}

void inspect_input(ID3D11ShaderResourceView* view, UINT slot) {
    D3D11_SHADER_RESOURCE_VIEW_DESC binding{};
    view->GetDesc(&binding);
    ComPtr<ID3D11Resource> resource;
    view->GetResource(&resource);
    if (!resource) return;
    ComPtr<ID3D11Texture2D> texture;
    std::string line = "NativeMotion input t" + std::to_string(slot)
        + " format=" + std::to_string(binding.Format) + " name=" + debug_name(resource.Get());
    if (SUCCEEDED(resource.As(&texture))) {
        D3D11_TEXTURE2D_DESC desc{};
        texture->GetDesc(&desc);
        line += " size=" + std::to_string(desc.Width) + "x" + std::to_string(desc.Height)
            + " samples=" + std::to_string(desc.SampleDesc.Count)
            + " bind=" + std::to_string(desc.BindFlags);
    }
    log(line);
}
}

temporal::DrawDecision NativeMotionProbe::first_draw(ID3D11DeviceContext* context,
    const temporal::PassEvent& event) noexcept {
    using temporal::DrawDecision;
    if (event.role != temporal::PassRole::TemporalResolve || complete()) return DrawDecision::Proceed;
    try {
        std::array<ID3D11ShaderResourceView*, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT> raw{};
        std::array<ComPtr<ID3D11ShaderResourceView>, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT> views;
        context->PSGetShaderResources(0, static_cast<UINT>(raw.size()), raw.data());
        for (UINT i = 0; i < raw.size(); ++i) views[i].Attach(raw[i]);
        log("NativeMotion TAA candidate frame=" + std::to_string(event.frame));
        for (UINT i = 0; i < views.size(); ++i)
            if (views[i]) inspect_input(views[i].Get(), i);
        log("NativeMotion inventory complete; resource semantics unconfirmed");
        ++samples_;
    } catch (...) {
        log("NativeMotion inventory failed");
    }
    return DrawDecision::Proceed;
}

namespace {
struct Survey {
    std::mutex mutex;
    NativeMotionProbe listener;
    unsigned cooldown = 0;
    bool recording = false;
    bool installed = false;
};

Survey& survey() {
    static Survey state;
    return state;
}
}

void begin_motion_inventory(IDXGISwapChain* swapchain) noexcept {
    auto& state = survey();
    std::lock_guard guard(state.mutex);
    auto& tracker = temporal::scene_tracker();
    if (tracker.active() || state.listener.complete()) return;
    if (state.cooldown > 0) {
        --state.cooldown;
        return;
    }
    state.cooldown = 59;
    auto target = access_swapchain(swapchain);
    if (!target) return;
    if (!state.installed) {
        if (!temporal::install_scene_hooks(target->context.Get())) return;
        state.installed = true;
        log("NativeMotion TAA inventory armed");
    }
    tracker.attach(&state.listener);
    tracker.set_active(true);
    state.recording = true;
    tracker.start_frame(target->backbuffer.Get(), temporal::TrackingMode::BindingsOnly);
}

void end_motion_inventory() noexcept {
    auto& state = survey();
    std::lock_guard guard(state.mutex);
    if (!state.recording) return;
    auto& tracker = temporal::scene_tracker();
    tracker.set_active(false);
    tracker.detach(&state.listener);
    state.recording = false;
}
}
