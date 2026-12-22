#include "renderer/renderer.hpp"
#include "common/logger.hpp"

namespace neuralfx {
void Renderer::record_dataset(ID3D11ShaderResourceView* depth) {
    if (config_.dataset_capture != DatasetCapture::On || !depth) return;
    if (!recorder_) recorder_ = std::make_unique<dataset::Recorder>(module_directory() / L"NeuralFX" / L"dataset");
    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    depth->GetResource(&resource);
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    if (!resource || FAILED(resource.As(&texture))) return;
    recorder_->capture(context_.Get(), resources_.copy(), texture.Get(), config_.raytracing);
}
}
