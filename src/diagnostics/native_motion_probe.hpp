#pragma once

#include "temporal/pass_listener.hpp"

#include <atomic>

namespace neuralfx::diagnostics {
void begin_motion_inventory(IDXGISwapChain* swapchain) noexcept;
void end_motion_inventory() noexcept;

class NativeMotionProbe final : public temporal::PassListener {
public:
    temporal::DrawDecision first_draw(ID3D11DeviceContext* context,
        const temporal::PassEvent& event) noexcept override;
    bool complete() const noexcept { return samples_.load() >= 3; }

private:
    std::atomic<unsigned> samples_{0};
};
}
