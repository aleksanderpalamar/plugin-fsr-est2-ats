#include "renderer/camera_motion_source.hpp"

namespace neuralfx {
HRESULT CameraMotionSource::initialize(ID3D11Device* device, const std::filesystem::path& shader_directory) {
    HRESULT result = resolve_frame_.initialize(device, shader_directory);
    if (SUCCEEDED(result)) result = motion_.initialize(device, shader_directory);
    return result;
}

bool CameraMotionSource::render(ID3D11DeviceContext* context, ID3D11Texture2D* scene_depth, ID3D11Buffer* resolve,
    temporal::RenderSize size) noexcept {
    if (!context || !scene_depth || !resolve) return false;
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    context->GetDevice(&device);
    if (!device || !targets_.prepare(device.Get(), scene_depth, size)) return false;
    targets_.copy_depth(context, scene_depth);
    auto* camera = resolve_frame_.run(context, resolve, size);
    if (!camera) return false;
    motion_.render(context, {targets_.depth(), camera, targets_.motion_target()}, size);
    return true;
}
}
