#include "atom/graphics/Sprite.hpp"

#include <cmath>

namespace atom {

void drawSprite(Renderer& renderer, const Sprite& sprite, Vec2 position) {
    const Rect destination{std::round(position.x), std::round(position.y), sprite.source.w, sprite.source.h};

    if (!sprite.texture.isValid()) {
        renderer.fillRect(destination, kMissingTextureColor);
        return;
    }
    renderer.drawTexture(sprite.texture, sprite.source, destination, sprite.flip);
}

} // namespace atom
