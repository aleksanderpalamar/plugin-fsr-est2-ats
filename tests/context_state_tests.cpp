#include "renderer/context_state.hpp"
#include "d3d11_test_device.hpp"

#include <d3d11_1.h>
#include <iostream>

using Microsoft::WRL::ComPtr;

namespace {
constexpr UINT bound_first = 16;
constexpr UINT bound_count = 16;

ComPtr<ID3D11Buffer> constant_buffer(ID3D11Device* device) {
    D3D11_BUFFER_DESC description{4096, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    ComPtr<ID3D11Buffer> buffer;
    device->CreateBuffer(&description, nullptr, &buffer);
    return buffer;
}

int restores_constant_range(ID3D11Device* device, ID3D11DeviceContext1* context) {
    auto game = constant_buffer(device);
    auto plugin = constant_buffer(device);
    if (!game || !plugin) return 10;
    ID3D11Buffer* bound = game.Get();
    context->PSSetConstantBuffers1(0, 1, &bound, &bound_first, &bound_count);
    {
        neuralfx::ContextState saved(context);
        ID3D11Buffer* replacement = plugin.Get();
        context->PSSetConstantBuffers(0, 1, &replacement);
    }
    ComPtr<ID3D11Buffer> restored;
    UINT first = 0;
    UINT count = 0;
    context->PSGetConstantBuffers1(0, 1, &restored, &first, &count);
    if (restored.Get() != game.Get()) return 11;
    if (first != bound_first || count != bound_count) {
        std::cerr << "restored range first=" << first << " count=" << count << "\n";
        return 12;
    }
    return 0;
}
}

int main() {
    auto gpu = neuralfx::testing::create_test_device();
    if (!gpu) {
        std::cerr << "D3D11 device unavailable\n";
        return 1;
    }
    ComPtr<ID3D11DeviceContext1> context;
    if (FAILED(gpu->context.As(&context))) {
        std::cerr << "D3D11.1 context unavailable\n";
        return 2;
    }
    return restores_constant_range(gpu->device.Get(), context.Get());
}
