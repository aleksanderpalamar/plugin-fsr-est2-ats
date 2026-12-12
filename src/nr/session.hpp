#pragma once

#include <d3d11.h>
#include <filesystem>
#include <memory>

namespace neuralfx::nr {
class Session {
public:
    virtual ~Session() = default;
    virtual void invalidate() noexcept = 0;
    virtual ID3D11ShaderResourceView* render(ID3D11Texture2D* source,
        ID3D11ShaderResourceView* motion, float strength) = 0;
};

std::unique_ptr<Session> open_session(const std::filesystem::path& path, ID3D11Device* host,
    ID3D11DeviceContext* context, ID3D11Texture2D* source);
void notify_detach() noexcept;
}
