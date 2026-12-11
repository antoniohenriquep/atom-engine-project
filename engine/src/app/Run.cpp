#include "atom/core/Game.hpp"
#include "atom/core/GameLoop.hpp"

#include <cstdio>
#include <exception>

namespace atom {

int run(Game& game, const PlatformConfig& config) {
    std::unique_ptr<Platform> platform;
    try {
        platform = createPlatform(config);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "atom: failed to start the platform: %s\n", e.what());
        return 1;
    }

    Input input;
    Renderer& renderer = platform->renderer();

    GameLoop loop;
    loop.setUpdate([&](double dt) {
        game.update(dt, input);
        input.endStep();
    });
    loop.setRender([&](double alpha) {
        game.render(renderer, alpha);
        renderer.present();
    });

    game.start(renderer);

    double previous = platform->now();
    while (!game.quitRequested() && platform->pollEvents(input)) {
        const double current = platform->now();
        loop.advance(current - previous);
        previous = current;
    }
    return 0;
}

} // namespace atom
