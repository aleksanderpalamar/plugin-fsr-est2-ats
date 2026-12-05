#include "upscale/device_ownership.hpp"

namespace neuralfx::upscale {
DeviceOwnership device_ownership(const void* owner, const void* current) noexcept {
    if (!owner) return DeviceOwnership::Unclaimed;
    return owner == current ? DeviceOwnership::Same : DeviceOwnership::Replaced;
}
}
