#pragma once

#include "config/config.hpp"
#include "dataset/dataset_schedule.hpp"

#include <d3d11.h>
#include <filesystem>

namespace neuralfx::dataset {
class Recorder {
public:
    explicit Recorder(std::filesystem::path directory) : directory_(std::move(directory)) {}
    void capture(ID3D11DeviceContext* context, ID3D11Texture2D* color, ID3D11Texture2D* depth,
        const RaytracingSettings& projection) noexcept;

private:
    bool save(ID3D11DeviceContext* context, ID3D11Texture2D* color, ID3D11Texture2D* depth,
        const RaytracingSettings& projection);

    std::filesystem::path directory_;
    Schedule schedule_{std::chrono::seconds(15), 100};
};
}
