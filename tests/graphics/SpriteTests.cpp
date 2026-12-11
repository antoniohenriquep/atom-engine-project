#include "FakeRenderer.hpp"

#include "atom/graphics/Sprite.hpp"
#include "atom/graphics/SpriteSheet.hpp"

#include <doctest/doctest.h>

using atom::Flip;
using atom::Rect;
using atom::Sprite;
using atom::TextureHandle;

TEST_CASE("TextureHandle id 0 is invalid") {
    CHECK_FALSE(TextureHandle{}.isValid());
    CHECK(TextureHandle{1}.isValid());
}

TEST_CASE("drawSprite draws the source rectangle at its original size") {
    FakeRenderer renderer;
    const Sprite sprite{TextureHandle{7}, Rect{16, 0, 16, 24}, Flip{}};

    atom::drawSprite(renderer, sprite, {100, 50});

    REQUIRE(renderer.drawTextures.size() == 1);
    const auto& call = renderer.drawTextures[0];
    CHECK(call.texture == TextureHandle{7});
    CHECK(call.source == Rect{16, 0, 16, 24});
    CHECK(call.destination == Rect{100, 50, 16, 24});
    CHECK(renderer.fillRects.empty());
}

TEST_CASE("drawSprite snaps the position to whole logical pixels") {
    FakeRenderer renderer;
    const Sprite sprite{TextureHandle{1}, Rect{0, 0, 16, 16}, Flip{}};

    atom::drawSprite(renderer, sprite, {10.4f, 20.6f});
    atom::drawSprite(renderer, sprite, {-3.6f, 0.5f});

    REQUIRE(renderer.drawTextures.size() == 2);
    CHECK(renderer.drawTextures[0].destination == Rect{10, 21, 16, 16});
    CHECK(renderer.drawTextures[1].destination == Rect{-4, 1, 16, 16});
}

TEST_CASE("drawSprite passes the flip to the renderer") {
    FakeRenderer renderer;
    const Sprite sprite{TextureHandle{1}, Rect{0, 0, 16, 16}, Flip{true, false}};

    atom::drawSprite(renderer, sprite, {0, 0});

    REQUIRE(renderer.drawTextures.size() == 1);
    CHECK(renderer.drawTextures[0].flip == Flip{true, false});
}

TEST_CASE("drawSprite shows a magenta box when the texture is missing") {
    FakeRenderer renderer;
    const Sprite sprite{TextureHandle{}, Rect{0, 0, 16, 16}, Flip{}};

    atom::drawSprite(renderer, sprite, {8, 8});

    CHECK(renderer.drawTextures.empty());
    REQUIRE(renderer.fillRects.size() == 1);
    CHECK(renderer.fillRects[0].rect == Rect{8, 8, 16, 16});
    CHECK(renderer.fillRects[0].color == atom::kMissingTextureColor);
}

TEST_CASE("Sprites can be built from SpriteSheet frames") {
    const atom::SpriteSheet sheet(16, 16, 3, 1);
    const Sprite sprite{TextureHandle{3}, sheet.frame(2), Flip{}};
    CHECK(sprite.source == Rect{32, 0, 16, 16});
}
