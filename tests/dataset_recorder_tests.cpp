#include "d3d11_test_device.hpp"
#include "dataset/dataset_file.hpp"
#include "dataset/dataset_recorder.hpp"

#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace neuralfx;
using namespace neuralfx::testing;

namespace {
ComPtr<ID3D11Texture2D> texture(ID3D11Device* device, DXGI_FORMAT format, const void* data, UINT pitch,
    UINT width = 4, UINT height = 2) {
    D3D11_TEXTURE2D_DESC description{width, height, 1, 1, format, {1, 0}, D3D11_USAGE_DEFAULT,
        D3D11_BIND_SHADER_RESOURCE, 0, 0};
    D3D11_SUBRESOURCE_DATA initial{data, pitch, 0};
    ComPtr<ID3D11Texture2D> result;
    device->CreateTexture2D(&description, &initial, &result);
    return result;
}

std::vector<char> only_file(const std::filesystem::path& directory) {
    std::vector<std::filesystem::path> files;
    if (!std::filesystem::exists(directory)) return {};
    for (const auto& entry : std::filesystem::directory_iterator(directory)) files.push_back(entry.path());
    if (files.size() != 1 || files.front().extension() != ".nfd") return {};
    std::ifstream file(files.front(), std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
}

int main() {
    auto gpu = create_test_device();
    if (!gpu) return 1;
    std::vector<std::uint8_t> pixels(4 * 2 * 4, 200);
    std::vector<float> depth(4 * 2, 0.25f);
    auto color = texture(gpu->device.Get(), DXGI_FORMAT_B8G8R8A8_UNORM, pixels.data(), 16);
    auto distance = texture(gpu->device.Get(), DXGI_FORMAT_R32_FLOAT, depth.data(), 16);
    if (!color || !distance) return 2;
    auto directory = std::filesystem::temp_directory_path() / "neuralfx-dataset-test";
    std::filesystem::remove_all(directory);
    dataset::Recorder recorder(directory);
    RaytracingSettings projection;
    projection.depth = DepthConvention::Reversed;
    recorder.capture(gpu->context.Get(), color.Get(), distance.Get(), projection);
    recorder.capture(gpu->context.Get(), color.Get(), distance.Get(), projection);
    auto bytes = only_file(directory);
    std::filesystem::remove_all(directory);
    if (bytes.size() != 8 + sizeof(dataset::Header) + 32 + 32) {
        std::cerr << "unexpected dataset file size " << bytes.size() << "\n";
        return 3;
    }
    dataset::Header header{};
    std::memcpy(&header, bytes.data() + 8, sizeof(header));
    if (header.width != 4 || header.color_format != DXGI_FORMAT_B8G8R8A8_UNORM) return 4;
    if (header.depth_format != DXGI_FORMAT_R32_FLOAT || header.reversed_depth != 1) return 5;
    float stored = 0.0f;
    std::memcpy(&stored, bytes.data() + 8 + sizeof(header) + 32, sizeof(stored));
    if (stored != 0.25f) return 6;
    std::vector<float> scaled(8 * 4);
    for (size_t index = 0; index < scaled.size(); ++index) scaled[index] = static_cast<float>(index);
    auto larger = texture(gpu->device.Get(), DXGI_FORMAT_R32_FLOAT, scaled.data(), 32, 8, 4);
    if (!larger) return 7;
    dataset::Recorder scaled_recorder(directory);
    scaled_recorder.capture(gpu->context.Get(), color.Get(), larger.Get(), projection);
    bytes = only_file(directory);
    std::filesystem::remove_all(directory);
    if (bytes.size() != 8 + sizeof(dataset::Header) + 32 + 32) {
        std::cerr << "scaled depth was not saved at color size (" << bytes.size() << " bytes)\n";
        return 8;
    }
    std::memcpy(&stored, bytes.data() + 8 + sizeof(header) + 32, sizeof(stored));
    return stored == 9.0f ? 0 : 9;
}
