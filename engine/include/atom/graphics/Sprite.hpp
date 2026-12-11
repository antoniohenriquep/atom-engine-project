#pragma once

#include "atom/graphics/Color.hpp"
#include "atom/graphics/Renderer.hpp"
#include "atom/graphics/Texture.hpp"
#include "atom/math/Rect.hpp"
#include "atom/math/Vec2.hpp"

namespace atom {

// Something to draw: which texture, which part of it and whether to mirror
// it. A sprite is plain data, cheap to copy; the texture itself stays in the
// Renderer. Use SpriteSheet::frame() to get the `source` of one frame.
struct Sprite {
    TextureHandle texture;
    Rect source; // in image pixels
    Flip flip;
};

// Drawn in place of a sprite whose texture failed to load, so the problem is
// obvious on screen instead of the sprite silently disappearing.
inline constexpr Color kMissingTextureColor{255, 0, 255, 255};

// Draw `sprite` with its top-left corner at `position` (logical pixels), at
// its original size.
//
// The position is rounded to whole logical pixels first. Interpolated
// positions are usually fractional, and pixel art drawn "between" pixels
// wobbles or looks blurry; snapping keeps every pixel on the grid.
void drawSprite(Renderer& renderer, const Sprite& sprite, Vec2 position);

} // namespace atom
