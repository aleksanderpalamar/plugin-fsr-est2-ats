#pragma once

#include "renderer/camera_motion_pass.hpp"
#include "renderer/motion_targets.hpp"
#include "renderer/resolve_frame_pass.hpp"

#include <d3d11.h>
#include <filesystem>

namespace neuralfx {
class CameraMotionSource {
public:
    HRESULT initialize(ID3D11Device* device, const std::filesystem::path& shader_directory);
    bool render(ID3D11DeviceContext* context, ID3D11Texture2D* scene_depth, ID3D11Buffer* resolve,
        temporal::RenderSize size) noexcept;
    const MotionTargets& targets() const noexcept { return targets_; }

private:
    ResolveFramePass resolve_frame_;
    CameraMotionPass motion_;
    MotionTargets targets_;
};
}
