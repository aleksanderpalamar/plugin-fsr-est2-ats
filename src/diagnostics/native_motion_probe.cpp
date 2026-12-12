#include "diagnostics/native_motion_probe.hpp"
#include "common/logger.hpp"

#include <array>
#include <string>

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
}
