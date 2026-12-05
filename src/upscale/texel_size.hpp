#pragma once

#include <dxgiformat.h>

#include <cstddef>
#include <optional>

namespace neuralfx::upscale {
std::optional<std::size_t> texel_bytes(DXGI_FORMAT format) noexcept;
bool carries_stencil_in_second_word(DXGI_FORMAT format) noexcept;
}
