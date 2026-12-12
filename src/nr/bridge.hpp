#pragma once

#include "nr/runtime.hpp"
#include "nr/session.hpp"
#include "nr/dispatch.hpp"
#include "upscale/dx12/dx12_context.hpp"
#include "upscale/dx12/shared_texture.hpp"

namespace neuralfx::nr {
class Bridge final : public Session {
public:
    bool open(const std::filesystem::path& path, ID3D11Device* host, ID3D11DeviceContext* context,
        ID3D11Texture2D* source);
    ID3D11ShaderResourceView* render(ID3D11Texture2D* source, ID3D11ShaderResourceView* motion, float strength) override;
    void invalidate() noexcept override { dispatch_.invalidate(); }

private:
    bool connect(ID3D11Device* device, ID3D11DeviceContext* context);
    bool copy_motion(ID3D11ShaderResourceView* view);
    Submission submit(ID3D12Resource* result);

    Microsoft::WRL::ComPtr<ID3D11Device5> host_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext4> context_;
    Microsoft::WRL::ComPtr<ID3D11Fence> fence_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view_;
    std::uint64_t sequence_{};
    std::unique_ptr<upscale::Dx12Context> gpu_;
    std::optional<upscale::SharedTexture> color_, motion_, output_;
    Runtime runtime_;
    Dispatch dispatch_;
};
}
