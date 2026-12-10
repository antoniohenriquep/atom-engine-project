#pragma once

#include "atom/graphics/Color.hpp"
#include "atom/math/Rect.hpp"

namespace atom {

// Drawing interface implemented by each platform backend.
//
// All coordinates are in logical pixels: the game always draws as if the
// screen had the logical resolution chosen in PlatformConfig, and the backend
// scales the result up to the real window.
//
// This first version only draws solid rectangles. Textures and sprites are
// added in the next step.
class Renderer {
public:
    virtual ~Renderer() = default;

    // Fill the whole logical screen with one color.
    virtual void clear(Color color) = 0;

    virtual void fillRect(const Rect& rect, Color color) = 0;
    virtual void drawRect(const Rect& rect, Color color) = 0;

    // Show what was drawn since the last present().
    virtual void present() = 0;
};

} // namespace atom
