#pragma once

#include "atom/graphics/Renderer.hpp"

#include <SDL3/SDL.h>

namespace atom::sdl3 {

// Renderer implemented with SDL_Renderer. Coordinates are logical pixels; SDL
// scales them to the window because the platform enabled logical presentation.
class Sdl3Renderer final : public Renderer {
public:
    explicit Sdl3Renderer(SDL_Renderer* renderer) : m_renderer(renderer) {}

    void clear(Color color) override;
    void fillRect(const Rect& rect, Color color) override;
    void drawRect(const Rect& rect, Color color) override;
    void present() override;

private:
    void setColor(Color color);

    SDL_Renderer* m_renderer; // owned by Sdl3Platform
};

} // namespace atom::sdl3
