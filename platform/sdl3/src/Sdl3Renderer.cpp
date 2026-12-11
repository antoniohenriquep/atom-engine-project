#include "Sdl3Renderer.hpp"

#include <filesystem>

namespace atom::sdl3 {

namespace {

SDL_FRect toSdl(const Rect& rect) {
    return {rect.x, rect.y, rect.w, rect.h};
}

// Relative paths are resolved from the folder of the executable instead of
// the current working directory, which changes depending on how the game is
// started (double click, terminal, IDE...).
std::string resolvePath(const std::string& path) {
    if (std::filesystem::path(path).is_absolute()) {
        return path;
    }
    const char* base = SDL_GetBasePath(); // owned by SDL, ends with a separator
    return base != nullptr ? std::string(base) + path : path;
}

} // namespace

Sdl3Renderer::~Sdl3Renderer() {
    for (const auto& entry : m_textures) {
        SDL_DestroyTexture(entry.second);
    }
}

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

SDL_Texture* Sdl3Renderer::find(TextureHandle texture) const {
    const auto it = m_textures.find(texture.id);
    return it != m_textures.end() ? it->second : nullptr;
}

TextureHandle Sdl3Renderer::loadTexture(const std::string& path) {
    // Decode the PNG into a surface (pixels in CPU memory)...
    SDL_Surface* surface = SDL_LoadPNG(resolvePath(path).c_str());
    if (surface == nullptr) {
        SDL_Log("atom: could not load texture '%s': %s", path.c_str(), SDL_GetError());
        return {};
    }
    // ...then upload it to the GPU as a texture. The surface is not needed
    // afterwards.
    SDL_Texture* texture = SDL_CreateTextureFromSurface(m_renderer, surface);
    SDL_DestroySurface(surface);
    if (texture == nullptr) {
        SDL_Log("atom: could not create texture '%s': %s", path.c_str(), SDL_GetError());
        return {};
    }

    // Nearest neighbor: each image pixel becomes a solid block when scaled up,
    // instead of being blurred with its neighbors (linear filtering).
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    // Use the PNG's alpha channel for transparency.
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);

    const TextureHandle handle{m_nextTextureId++};
    m_textures.emplace(handle.id, texture);
    return handle;
}

Vec2 Sdl3Renderer::textureSize(TextureHandle texture) const {
    SDL_Texture* sdlTexture = find(texture);
    if (sdlTexture == nullptr) {
        return {};
    }
    float width = 0.0f;
    float height = 0.0f;
    SDL_GetTextureSize(sdlTexture, &width, &height);
    return {width, height};
}

void Sdl3Renderer::destroyTexture(TextureHandle texture) {
    const auto it = m_textures.find(texture.id);
    if (it == m_textures.end()) {
        return;
    }
    SDL_DestroyTexture(it->second);
    m_textures.erase(it);
}

void Sdl3Renderer::drawTexture(TextureHandle texture, const Rect& source, const Rect& destination, Flip flip) {
    SDL_Texture* sdlTexture = find(texture);
    if (sdlTexture == nullptr) {
        return;
    }
    const SDL_FRect src = toSdl(source);
    const SDL_FRect dst = toSdl(destination);

    int mode = SDL_FLIP_NONE;
    if (flip.horizontal) {
        mode |= SDL_FLIP_HORIZONTAL;
    }
    if (flip.vertical) {
        mode |= SDL_FLIP_VERTICAL;
    }
    // "Rotated" because that is the SDL function that accepts a flip; the
    // angle is 0, so nothing is actually rotated.
    SDL_RenderTextureRotated(m_renderer, sdlTexture, &src, &dst, 0.0, nullptr, static_cast<SDL_FlipMode>(mode));
}

} // namespace atom::sdl3
