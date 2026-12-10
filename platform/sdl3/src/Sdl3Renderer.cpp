#include "Sdl3Renderer.hpp"

namespace atom::sdl3 {

namespace {

SDL_FRect toSdl(const Rect& rect) {
    return {rect.x, rect.y, rect.w, rect.h};
}

} // namespace

void Sdl3Renderer::setColor(Color color) {
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
}

void Sdl3Renderer::clear(Color color) {
    setColor(color);
    SDL_RenderClear(m_renderer);
}

void Sdl3Renderer::fillRect(const Rect& rect, Color color) {
    const SDL_FRect r = toSdl(rect);
    setColor(color);
    SDL_RenderFillRect(m_renderer, &r);
}

void Sdl3Renderer::drawRect(const Rect& rect, Color color) {
    const SDL_FRect r = toSdl(rect);
    setColor(color);
    SDL_RenderRect(m_renderer, &r);
}

void Sdl3Renderer::present() {
    SDL_RenderPresent(m_renderer);
}

} // namespace atom::sdl3
