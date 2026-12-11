// Example: move a square with the arrow keys (or WASD).
//
// Shows the pieces of the first engine step working together:
//   - atom::run() opens the window and drives the fixed timestep loop;
//   - update() runs 60 times per second and reads the keyboard;
//   - render() interpolates between the last two positions so movement stays
//     smooth on monitors faster than 60 Hz;
//   - the logical resolution is chosen in main() (try the other presets).
//
// Controls: arrows / WASD move, Escape quits.

#include <atom/core/Game.hpp>
#include <atom/math/Vec2.hpp>

#include <algorithm>

namespace {

class MoveSquare final : public atom::Game {
public:
    explicit MoveSquare(atom::Resolution screen) : m_screen(screen) {}

    void start(atom::Renderer& /*renderer*/) override {
        m_position = {(static_cast<float>(m_screen.width) - kSize) / 2.0f,
                      (static_cast<float>(m_screen.height) - kSize) / 2.0f};
        m_previous = m_position;
    }

    void update(double dt, const atom::Input& input) override {
        using atom::Key;

        if (input.wasPressed(Key::Escape)) {
            quit();
        }

        // Remember where we were, for interpolation in render().
        m_previous = m_position;

        atom::Vec2 direction{input.axis(Key::Left, Key::Right) + input.axis(Key::A, Key::D),
                             input.axis(Key::Up, Key::Down) + input.axis(Key::W, Key::S)};
        // Normalize so diagonal movement is not faster than straight movement.
        direction = direction.normalized();

        m_position += direction * (kSpeed * static_cast<float>(dt));

        // Keep the square inside the logical screen.
        m_position.x = std::clamp(m_position.x, 0.0f, static_cast<float>(m_screen.width) - kSize);
        m_position.y = std::clamp(m_position.y, 0.0f, static_cast<float>(m_screen.height) - kSize);
    }

    void render(atom::Renderer& renderer, double alpha) override {
        renderer.clear({24, 26, 33, 255});

        // Outline of the logical screen, to show where the game area is.
        renderer.drawRect({0.0f, 0.0f, static_cast<float>(m_screen.width), static_cast<float>(m_screen.height)},
                          {70, 76, 92, 255});

        const atom::Vec2 drawn = atom::lerp(m_previous, m_position, static_cast<float>(alpha));
        renderer.fillRect({drawn.x, drawn.y, kSize, kSize}, {255, 196, 0, 255});
    }

private:
    static constexpr float kSize = 16.0f;   // logical pixels
    static constexpr float kSpeed = 120.0f; // logical pixels per second

    atom::Resolution m_screen;
    atom::Vec2 m_position;
    atom::Vec2 m_previous;
};

} // namespace

int main() {
    atom::PlatformConfig config;
    config.title = "Atom Engine - move the square";
    // Try resolutions::Wide320, Wide480, Classic480, Classic640...
    config.logicalResolution = atom::resolutions::Wide640;
    config.windowScale = 2;

    MoveSquare game(config.logicalResolution);
    return atom::run(game, config);
}
