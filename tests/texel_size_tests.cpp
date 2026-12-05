#include "upscale/texel_size.hpp"

using neuralfx::upscale::carries_stencil_in_second_word;
using neuralfx::upscale::texel_bytes;

int main() {
    if (texel_bytes(DXGI_FORMAT_D16_UNORM) != 2u) return 1;
    if (texel_bytes(DXGI_FORMAT_R16_TYPELESS) != 2u) return 2;
    if (texel_bytes(DXGI_FORMAT_R8_UNORM) != 1u) return 3;
    if (texel_bytes(DXGI_FORMAT_R24G8_TYPELESS) != 4u) return 4;
    if (texel_bytes(DXGI_FORMAT_R16G16_FLOAT) != 4u) return 5;
    if (texel_bytes(DXGI_FORMAT_R32G8X24_TYPELESS) != 8u) return 6;
    if (texel_bytes(DXGI_FORMAT_R16G16B16A16_FLOAT) != 8u) return 7;
    if (texel_bytes(DXGI_FORMAT_BC1_UNORM)) return 8;
    if (!carries_stencil_in_second_word(DXGI_FORMAT_R32G8X24_TYPELESS)) return 9;
    if (carries_stencil_in_second_word(DXGI_FORMAT_D16_UNORM)) return 10;
    return 0;
}
