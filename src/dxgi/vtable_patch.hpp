#pragma once

#include "dxgi/vtable_guard.hpp"

#include <windows.h>
#include <bit>

namespace neuralfx {
template <typename Function>
bool patch_vtable(IUnknown* object, size_t index, Function replacement, Function& original) noexcept {
    auto** table = *reinterpret_cast<void***>(object);
    void* address = std::bit_cast<void*>(replacement);
    auto* stored = reinterpret_cast<void* volatile*>(&original);
    if (table[index] == address) {
        guard_slot(object, index, address, stored);
        return true;
    }
    if (original && module_of(table[index]) != module_of(std::bit_cast<void*>(original))) return false;
    original = std::bit_cast<Function>(table[index]);
    if (!write_slot(&table[index], address)) {
        original = nullptr;
        return false;
    }
    guard_slot(object, index, address, stored);
    return true;
}
}
