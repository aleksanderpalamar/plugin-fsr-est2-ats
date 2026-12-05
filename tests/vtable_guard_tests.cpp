#include "dxgi/vtable_patch.hpp"

#include <iostream>

namespace {
struct Fake : IUnknown {
    ULONG references = 1;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** output) override {
        *output = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++references; }
    ULONG STDMETHODCALLTYPE Release() override { return --references; }
};

using Value = int(STDMETHODCALLTYPE*)(IUnknown*);
constexpr std::size_t value_index = 3;
Value original = nullptr;

int STDMETHODCALLTYPE first_variant(IUnknown*) { return 1; }
int STDMETHODCALLTYPE second_variant(IUnknown*) { return 2; }
int STDMETHODCALLTYPE hooked(IUnknown* object) { return original(object) + 100; }

Fake fake;
void** heap_table = new void*[value_index + 1]{};

int call(IUnknown* object) {
    auto** table = *reinterpret_cast<void***>(object);
    return reinterpret_cast<Value>(table[value_index])(object);
}

void** table_of(IUnknown* object) {
    return *reinterpret_cast<void***>(object);
}
}

int main() {
    for (std::size_t index = 0; index < value_index; ++index) heap_table[index] = table_of(&fake)[index];
    heap_table[value_index] = reinterpret_cast<void*>(&first_variant);
    *reinterpret_cast<void***>(&fake) = heap_table;

    if (!neuralfx::patch_vtable<Value>(&fake, value_index, &hooked, original)) return 10;
    if (call(&fake) != 101) return 11;
    heap_table[value_index] = reinterpret_cast<void*>(&second_variant);
    if (call(&fake) != 2) return 12;
    neuralfx::refresh_guarded_slots();
    if (call(&fake) != 102) return 13;
    if (original != &second_variant) return 14;

    void* foreign = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetTickCount"));
    heap_table[value_index] = foreign;
    neuralfx::refresh_guarded_slots();
    if (heap_table[value_index] != foreign || original != &second_variant) return 20;
    heap_table[value_index] = reinterpret_cast<void*>(&hooked);
    neuralfx::refresh_guarded_slots();
    if (call(&fake) != 102) return 21;

    return fake.references >= 2 ? 0 : 30;
}
