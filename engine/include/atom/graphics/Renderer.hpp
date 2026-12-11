#pragma once

#include "atom/graphics/Color.hpp"
#include "atom/graphics/Texture.hpp"
#include "atom/math/Rect.hpp"
#include "atom/math/Vec2.hpp"

#include <string>

namespace atom {

// Drawing interface implemented by each platform backend.
//
// All coordinates are in logical pixels: the game always draws as if the
// screen had the logical resolution chosen in PlatformConfig, and the backend
// scales the result up to the real window.
//
// Textures are loaded and owned by the renderer. The game only holds
// TextureHandle values; every texture is released when the renderer is
// destroyed (when the window closes), or earlier with destroyTexture().
class Renderer {
public:
    virtual ~Renderer() = default;

    // Fill the whole logical screen with one color.
    virtual void clear(Color color) = 0;

    virtual void fillRect(const Rect& rect, Color color) = 0;
    virtual void drawRect(const Rect& rect, Color color) = 0;

    // Load a PNG image. Relative paths start at the folder of the executable,
    // so "assets/hero.png" works no matter where the game is started from.
    // Returns an invalid handle (and logs the reason) if loading fails.
    // Textures are drawn with nearest neighbor filtering, which keeps pixel art
    // sharp when it is scaled up.
    virtual TextureHandle loadTexture(const std::string& path) = 0;

    // Size of the texture in pixels, or (0, 0) for an invalid handle.
    virtual Vec2 textureSize(TextureHandle texture) const = 0;

    // Release a texture before the renderer is destroyed. The handle becomes
    // invalid; destroying an invalid handle does nothing.
    virtual void destroyTexture(TextureHandle texture) = 0;

    // Draw the `source` rectangle of the texture (in image pixels) into the
    // `destination` rectangle (in logical pixels), optionally mirrored. If the
    // sizes differ the image is stretched. Invalid handles draw nothing.
    virtual void drawTexture(TextureHandle texture, const Rect& source, const Rect& destination, Flip flip) = 0;

    // Show what was drawn since the last present().
    virtual void present() = 0;
};

} // namespace atom
