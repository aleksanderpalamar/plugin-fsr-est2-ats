#pragma once

#include <windows.h>
#include <unknwn.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <mutex>

namespace neuralfx {
struct GuardedSlot {
    IUnknown* object = nullptr;
    std::size_t index = 0;
    void* replacement = nullptr;
    void* volatile* original = nullptr;
    HMODULE owner = nullptr;
};

inline constexpr std::size_t guarded_slot_capacity = 64;
inline std::array<GuardedSlot, guarded_slot_capacity> guarded_slots{};
inline std::atomic<std::size_t> guarded_slot_count{0};
inline std::mutex guarded_slot_mutex;

inline HMODULE module_of(const void* address) noexcept {
    HMODULE module = nullptr;
    constexpr DWORD flags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
    if (!address || !GetModuleHandleExW(flags, static_cast<LPCWSTR>(address), &module)) return nullptr;
    return module;
}

inline bool write_slot(void** slot, void* value) noexcept {
    DWORD protection = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &protection)) return false;
    InterlockedExchangePointer(reinterpret_cast<PVOID volatile*>(slot), value);
    DWORD unused = 0;
    VirtualProtect(slot, sizeof(void*), protection, &unused);
    return true;
}

inline bool rewritable_table(IUnknown* object) noexcept {
    return module_of(*reinterpret_cast<void**>(object)) == nullptr;
}

inline void guard_slot(IUnknown* object, std::size_t index, void* replacement, void* volatile* original) noexcept {
    if (!object || !rewritable_table(object)) return;
    std::lock_guard lock(guarded_slot_mutex);
    std::size_t count = guarded_slot_count.load(std::memory_order_relaxed);
    for (std::size_t entry = 0; entry < count; ++entry)
        if (guarded_slots[entry].object == object && guarded_slots[entry].index == index) return;
    if (count == guarded_slot_capacity) return;
    object->AddRef();
    guarded_slots[count] = {object, index, replacement, original, module_of(*original)};
    guarded_slot_count.store(count + 1, std::memory_order_release);
}

inline void refresh_guarded_slots() noexcept {
    std::size_t count = guarded_slot_count.load(std::memory_order_acquire);
    for (std::size_t entry = 0; entry < count; ++entry) {
        auto& guarded = guarded_slots[entry];
        auto** table = *reinterpret_cast<void***>(guarded.object);
        void* current = table[guarded.index];
        if (current == guarded.replacement || !guarded.owner || module_of(current) != guarded.owner) continue;
        InterlockedExchangePointer(guarded.original, current);
        write_slot(&table[guarded.index], guarded.replacement);
    }
}
}
