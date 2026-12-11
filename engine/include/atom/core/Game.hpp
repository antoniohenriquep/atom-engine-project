#pragma once

#include "atom/graphics/Renderer.hpp"
#include "atom/input/Input.hpp"
#include "atom/platform/Platform.hpp"

namespace atom {

// Base class for a game. Override the hooks you need and pass an instance to
// atom::run(), which owns the window and the game loop.
class Game {
public:
    virtual ~Game() = default;

    // Called once, after the window exists and before the first update.
    // Load textures and other assets here with the renderer.
    virtual void start(Renderer& /*renderer*/) {}

    // Called at a fixed rate (60 times per second by default). Move things,
    // read input and run game logic here. `dt` is always the same value.
    virtual void update(double dt, const Input& input) = 0;

    // Called once per rendered frame. `alpha` in [0, 1) says how far we are
    // between the last update and the next one (for interpolation).
    virtual void render(Renderer& renderer, double alpha) = 0;

    // Ask run() to stop after the current frame.
    void quit() { m_quitRequested = true; }
    bool quitRequested() const { return m_quitRequested; }

private:
    bool m_quitRequested = false;
};

// Create the platform, then run the game until the window is closed or the
// game calls quit(). Returns 0 on success, 1 if the platform failed to start.
int run(Game& game, const PlatformConfig& config = {});

} // namespace atom
