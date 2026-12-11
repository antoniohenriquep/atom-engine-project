// Example: walk a pixel art character around with the arrow keys (or WASD).
//
// Shows the engine pieces working together:
//   - atom::run() opens the window and drives the fixed timestep loop;
//   - start() loads the sprite sheet once the renderer exists;
//   - update() runs 60 times per second, reads the keyboard and picks the
//     frame that matches the direction the character faces;
//   - render() interpolates between the last two positions so movement stays
//     smooth on monitors faster than 60 Hz, and draws the current frame;
//   - the logical resolution is chosen in main() (try the other presets).
//
// assets/hero.png has three 16x16 frames: facing down, facing up and facing
// right. Facing left reuses the right frame, mirrored.
//
// Controls: arrows / WASD move, Escape quits.

#include <atom/core/Game.hpp>
#include <atom/graphics/Sprite.hpp>
#include <atom/graphics/SpriteSheet.hpp>
#include <atom/math/Vec2.hpp>

#include <algorithm>

namespace {

// Frame numbers in assets/hero.png.
enum HeroFrame { FacingDown = 0, FacingUp = 1, FacingRight = 2 };

class MoveHero final : public atom::Game {
public:
    explicit MoveHero(atom::Resolution screen) : m_screen(screen) {}

    void start(atom::Renderer& renderer) override {
        // If the file is missing, loadTexture() returns an invalid handle and
        // drawSprite() shows a magenta box instead: the game keeps running.
        m_texture = renderer.loadTexture("assets/hero.png");

        m_position = {static_cast<float>(m_screen.width - kSize) / 2.0f,
                      static_cast<float>(m_screen.height - kSize) / 2.0f};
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

        // Keep the character inside the logical screen.
        const auto size = static_cast<float>(kSize);
        m_position.x = std::clamp(m_position.x, 0.0f, static_cast<float>(m_screen.width) - size);
        m_position.y = std::clamp(m_position.y, 0.0f, static_cast<float>(m_screen.height) - size);

        updateFacing(direction);
    }

    void render(atom::Renderer& renderer, double alpha) override {
        renderer.clear({66, 82, 107, 255});

        // Outline of the logical screen, to show where the game area is.
        renderer.drawRect({0.0f, 0.0f, static_cast<float>(m_screen.width), static_cast<float>(m_screen.height)},
                          {110, 128, 156, 255});

        const atom::Sprite hero{m_texture, m_sheet.frame(m_frame), atom::Flip{m_flipped, false}};
        const atom::Vec2 drawn = atom::lerp(m_previous, m_position, static_cast<float>(alpha));
        atom::drawSprite(renderer, hero, drawn);
    }

private:
    // Pick the frame from the movement. Sideways wins over up and down, and
    // when the character stops it keeps facing the last direction.
    void updateFacing(atom::Vec2 direction) {
        if (direction.x != 0.0f) {
            m_frame = FacingRight;
            m_flipped = direction.x < 0.0f; // facing left = facing right, mirrored
        } else if (direction.y < 0.0f) {
            m_frame = FacingUp;
            m_flipped = false;
        } else if (direction.y > 0.0f) {
            m_frame = FacingDown;
            m_flipped = false;
        }
    }

    static constexpr int kSize = 16;        // frame size in logical pixels
    static constexpr float kSpeed = 120.0f; // logical pixels per second

    atom::Resolution m_screen;
    atom::TextureHandle m_texture;
    atom::SpriteSheet m_sheet{kSize, kSize, 3, 1}; // 3 frames in one row
    int m_frame = FacingDown;
    bool m_flipped = false;
    atom::Vec2 m_position;
    atom::Vec2 m_previous;
};

} // namespace

int main() {
    atom::PlatformConfig config;
    config.title = "Atom Engine - move the hero";
    // Try resolutions::Wide320, Wide480, Classic480, Classic640...
    config.logicalResolution = atom::resolutions::Wide640;
    config.windowScale = 2;

    MoveHero game(config.logicalResolution);
    return atom::run(game, config);
}
