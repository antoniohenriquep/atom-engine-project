#include "Sdl3Renderer.hpp"

#include "atom/platform/Platform.hpp"

#include <SDL3/SDL.h>

#include <memory>
#include <stdexcept>
#include <string>

namespace atom {
namespace sdl3 {
namespace {

// Scancodes describe the physical position of a key, not the letter printed
// on it. Using them keeps WASD in the same place on QWERTY, AZERTY or ABNT2.
Key translate(SDL_Scancode code) {
    switch (code) {
    case SDL_SCANCODE_LEFT:
        return Key::Left;
    case SDL_SCANCODE_RIGHT:
        return Key::Right;
    case SDL_SCANCODE_UP:
        return Key::Up;
    case SDL_SCANCODE_DOWN:
        return Key::Down;
    case SDL_SCANCODE_W:
        return Key::W;
    case SDL_SCANCODE_A:
        return Key::A;
    case SDL_SCANCODE_S:
        return Key::S;
    case SDL_SCANCODE_D:
        return Key::D;
    case SDL_SCANCODE_Z:
        return Key::Z;
    case SDL_SCANCODE_X:
        return Key::X;
    case SDL_SCANCODE_C:
        return Key::C;
    case SDL_SCANCODE_SPACE:
        return Key::Space;
    case SDL_SCANCODE_RETURN:
        return Key::Enter;
    case SDL_SCANCODE_ESCAPE:
        return Key::Escape;
    default:
        return Key::Unknown;
    }
}

[[noreturn]] void fail(const char* what) {
    throw std::runtime_error(std::string(what) + ": " + SDL_GetError());
}

class Sdl3Platform final : public Platform {
public:
    explicit Sdl3Platform(const PlatformConfig& config) {
        const Resolution logical = config.logicalResolution.isValid() ? config.logicalResolution
                                                                      : resolutions::Default;
        const int scale = config.windowScale > 0 ? config.windowScale : 1;

        if (!SDL_Init(SDL_INIT_VIDEO)) {
            fail("SDL_Init failed");
        }
        if (!SDL_CreateWindowAndRenderer(config.title.c_str(), logical.width * scale, logical.height * scale,
                                         SDL_WINDOW_RESIZABLE, &m_window, &m_sdlRenderer)) {
            SDL_Quit();
            fail("SDL_CreateWindowAndRenderer failed");
        }

        SDL_SetRenderVSync(m_sdlRenderer, config.vsync ? 1 : 0);

        // The game draws in logical pixels; SDL scales the picture to the
        // window by whole numbers only and centers it, filling the rest with
        // black bars. That keeps pixel art crisp at any window size.
        SDL_SetRenderLogicalPresentation(m_sdlRenderer, logical.width, logical.height,
                                         SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);

        m_renderer = std::make_unique<Sdl3Renderer>(m_sdlRenderer);
    }

    ~Sdl3Platform() override {
        m_renderer.reset();
        SDL_DestroyRenderer(m_sdlRenderer);
        SDL_DestroyWindow(m_window);
        SDL_Quit();
    }

    Sdl3Platform(const Sdl3Platform&) = delete;
    Sdl3Platform& operator=(const Sdl3Platform&) = delete;

    bool pollEvents(Input& input) override {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_EVENT_QUIT:
                return false;
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                // Ignore the OS auto-repeat: a held key is one press.
                if (!event.key.repeat) {
                    input.setKey(translate(event.key.scancode), event.type == SDL_EVENT_KEY_DOWN);
                }
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                // Key-up events are not delivered while unfocused; without
                // this a key held during alt-tab would stay "down" forever.
                input.releaseAll();
                break;
            default:
                break;
            }
        }
        return true;
    }

    double now() const override {
        return static_cast<double>(SDL_GetPerformanceCounter()) /
               static_cast<double>(SDL_GetPerformanceFrequency());
    }

    Renderer& renderer() override { return *m_renderer; }

private:
    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_sdlRenderer = nullptr;
    std::unique_ptr<Sdl3Renderer> m_renderer;
};

} // namespace
} // namespace sdl3

std::unique_ptr<Platform> createPlatform(const PlatformConfig& config) {
    return std::make_unique<sdl3::Sdl3Platform>(config);
}

} // namespace atom
