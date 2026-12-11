#pragma once

#include "atom/graphics/Renderer.hpp"

#include <string>
#include <vector>

// A Renderer that draws nothing and only records what it was asked to do, so
// tests can check the calls without opening a window.
class FakeRenderer final : public atom::Renderer {
public:
    struct FillRectCall {
        atom::Rect rect;
        atom::Color color;
    };
    struct DrawTextureCall {
        atom::TextureHandle texture;
        atom::Rect source;
        atom::Rect destination;
        atom::Flip flip;
    };

    std::vector<FillRectCall> fillRects;
    std::vector<DrawTextureCall> drawTextures;

    void clear(atom::Color) override {}
    void fillRect(const atom::Rect& rect, atom::Color color) override { fillRects.push_back({rect, color}); }
    void drawRect(const atom::Rect&, atom::Color) override {}
    void present() override {}

    atom::TextureHandle loadTexture(const std::string&) override { return {}; }
    atom::Vec2 textureSize(atom::TextureHandle) const override { return {}; }
    void destroyTexture(atom::TextureHandle) override {}
    void drawTexture(atom::TextureHandle texture, const atom::Rect& source, const atom::Rect& destination,
                     atom::Flip flip) override {
        drawTextures.push_back({texture, source, destination, flip});
    }
};
