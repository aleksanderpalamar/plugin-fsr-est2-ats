#include "upscale/device_ownership.hpp"

using neuralfx::upscale::DeviceOwnership;
using neuralfx::upscale::device_ownership;

int main() {
    int first = 0;
    int second = 0;
    if (device_ownership(nullptr, &first) != DeviceOwnership::Unclaimed) return 1;
    if (device_ownership(&first, &first) != DeviceOwnership::Same) return 2;
    if (device_ownership(&first, &second) != DeviceOwnership::Replaced) return 3;
    return 0;
}
