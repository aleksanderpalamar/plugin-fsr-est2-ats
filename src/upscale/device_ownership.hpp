#pragma once

namespace neuralfx::upscale {
enum class DeviceOwnership { Unclaimed, Same, Replaced };

DeviceOwnership device_ownership(const void* owner, const void* current) noexcept;
}
