#pragma once

#include <cstdint>

namespace atom {

// 8-bit RGBA color. a = 255 is fully opaque.
struct Color {
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
    std::uint8_t a = 255;

    constexpr bool operator==(const Color&) const = default;
};

} // namespace atom
