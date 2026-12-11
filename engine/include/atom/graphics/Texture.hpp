#pragma once

#include <cstdint>

namespace atom {

// Identifies a texture (an image already uploaded to the GPU) owned by the
// Renderer that loaded it.
//
// The core never sees the backend's texture type (SDL_Texture, a console SDK
// type...), only this number. Id 0 means "no texture": it is what a
// default-constructed handle holds and what loadTexture() returns on failure.
struct TextureHandle {
    std::uint32_t id = 0;

    constexpr bool isValid() const { return id != 0; }
    constexpr bool operator==(const TextureHandle&) const = default;
};

// Mirror an image when drawing it. Drawing a character facing right and
// flipping it horizontally saves drawing the left facing version.
struct Flip {
    bool horizontal = false;
    bool vertical = false;

    constexpr bool operator==(const Flip&) const = default;
};

} // namespace atom
