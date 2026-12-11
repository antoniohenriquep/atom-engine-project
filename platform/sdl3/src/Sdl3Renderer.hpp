#pragma once

#include "atom/graphics/Renderer.hpp"

#include <SDL3/SDL.h>

#include <cstdint>
#include <unordered_map>

namespace atom::sdl3 {

// Renderer implemented with SDL_Renderer. Coordinates are logical pixels; SDL
// scales them to the window because the platform enabled logical presentation.
class Sdl3Renderer final : public Renderer {
public:
    explicit Sdl3Renderer(SDL_Renderer* renderer) : m_renderer(renderer) {}
    ~Sdl3Renderer() override;

    Sdl3Renderer(const Sdl3Renderer&) = delete;
    Sdl3Renderer& operator=(const Sdl3Renderer&) = delete;

    void clear(Color color) override;
    void fillRect(const Rect& rect, Color color) override;
    void drawRect(const Rect& rect, Color color) override;
    void present() override;

    TextureHandle loadTexture(const std::string& path) override;
    Vec2 textureSize(TextureHandle texture) const override;
    void destroyTexture(TextureHandle texture) override;
    void drawTexture(TextureHandle texture, const Rect& source, const Rect& destination, Flip flip) override;

private:
    void setColor(Color color);
    SDL_Texture* find(TextureHandle texture) const;

    SDL_Renderer* m_renderer; // owned by Sdl3Platform
    std::unordered_map<std::uint32_t, SDL_Texture*> m_textures;
    std::uint32_t m_nextTextureId = 1; // 0 is the invalid handle
};

} // namespace atom::sdl3
