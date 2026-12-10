# Step 4.1 explained: game loop, window and input

_Last updated: 2026-12-10_

## Summary

The engine now opens a window, reads the keyboard and runs a game loop with a fixed 1/60 s step; the `move_square` example moves a square with the arrow keys. It builds with no warnings on GCC 13 and Clang 18, all 22 tests pass and the example runs without crashing.

| File | Layer | Contents |
| --- | --- | --- |
| `engine/include/atom/math/Vec2.hpp` | core | 2D vector, `lerp` |
| `engine/include/atom/math/Rect.hpp` | core | axis-aligned rectangle |
| `engine/include/atom/graphics/Color.hpp` | core | 8-bit RGBA color |
| `engine/include/atom/graphics/Renderer.hpp` | core (interface) | `clear`, `fillRect`, `drawRect`, `present` |
| `engine/include/atom/input/Keys.hpp`, `Input.hpp` | core | engine keys and keyboard state |
| `engine/include/atom/platform/Resolution.hpp` | core | logical resolution and the 6 presets |
| `engine/include/atom/platform/Platform.hpp` | core (interface) | `Platform`, `PlatformConfig`, `createPlatform()` |
| `engine/include/atom/core/GameLoop.hpp` + `.cpp` | core | the fixed-step loop |
| `engine/include/atom/core/Game.hpp` + `src/app/Run.cpp` | application | `Game` base class and `atom::run()` |
| `platform/sdl3/src/Sdl3Platform.cpp` | SDL3 backend | window, events, clock |
| `platform/sdl3/src/Sdl3Renderer.hpp` + `.cpp` | SDL3 backend | drawing with `SDL_Renderer` |
| `examples/move_square/main.cpp` | example | the moving square |
| `tests/...` | tests | game loop, input, resolution, math |

CMake gained two new targets: `atom_engine` (what a game links against: `run()` + core + backend) and the example, controlled by the `ATOM_BUILD_EXAMPLES` option.

## How the pieces fit together

Your game only writes `update` and `render`; `atom::run()` takes care of the window, the clock, the keyboard and the loop's pacing.

```mermaid
flowchart TD
    main["main()<br/>creates the Game and calls atom::run(game, config)"]
    subgraph run["atom::run() · src/app/Run.cpp"]
        plat["Platform<br/>pollEvents() and now(), every frame"]
        input["Input<br/>setKey() on every key event<br/>endStep() after every update"]
        loop["GameLoop<br/>advance(frame time)"]
        upd["Game::update(dt, input)<br/>60 times per second"]
        rnd["Game::render(renderer, alpha)<br/>once per frame"]
        ren["Renderer<br/>clear, fillRect, drawRect, present"]
    end
    main --> run
    plat -- keys --> input
    plat -- frame time --> loop
    input -- reads keys --> upd
    loop -- dt = 1/60 s --> upd
    loop -- alpha --> rnd
    rnd -- draws --> ren
```

Every frame, the platform hands the keys to `Input` and the elapsed time to `GameLoop`. The loop calls `update` as many times as the time requires (always with the same `dt`) and then `render` once, which draws through the `Renderer`. Only `Platform` and `Renderer` depend on SDL: they are the interfaces the SDL3 backend implements.

## Fixed timestep game loop

`GameLoop` separates simulation time from screen time: the game always advances in steps of exactly 1/60 s and draws once per frame, whether the monitor runs at 60 Hz or 240 Hz.

Without this, a game that moves the character "a little every frame" runs faster on faster monitors, and physics (jumps, collisions) behaves differently depending on the frame rate. With a fixed step, the same input always produces the same result.

The heart of it is `GameLoop::advance(frameTime)`, called once per frame with the real time that passed:

```cpp
m_accumulator += std::clamp(frameTime, 0.0, maxFrameTime);

while (m_accumulator >= m_fixedDelta && steps < m_maxStepsPerFrame) {
    m_update(m_fixedDelta);        // always 1/60 s
    m_accumulator -= m_fixedDelta;
    ++steps;
}

m_render(m_accumulator / m_fixedDelta); // alpha between 0 and 1
```

1. **Accumulator.** Real time goes into a "bank". Each update spends 1/60 s from it. A 1/120 s frame (120 Hz monitor) sometimes runs zero updates; a 1/30 s frame runs two.
2. **Alpha.** What is left in the bank, divided by the step, tells how far along we are towards the next update. If half a step is left, `alpha` = 0.5. Drawing uses it to interpolate between the previous and current positions, so motion stays smooth even when updates and frames do not line up.
3. **Spiral of death.** If a frame takes very long (a breakpoint, dragging the window), the loop would try to run hundreds of updates to "catch up", making the next frame even slower. That is why a frame's time is capped at 5 steps (`maxStepsPerFrame`); for that moment the game just runs in slow motion.
4. **No clock of its own.** `GameLoop` does not read the clock: the caller passes the time in. That keeps it platform independent and testable with made-up times.

`atom::run()` in `src/app/Run.cpp` wires it all up: it creates the platform, connects `update` to `Game::update` (followed by `input.endStep()`) and `render` to `Game::render` (followed by `renderer.present()`), and repeats while the window is open:

```cpp
double previous = platform->now();
while (!game.quitRequested() && platform->pollEvents(input)) {
    const double current = platform->now();
    loop.advance(current - previous);
    previous = current;
}
```

## Input

The `Input` class keeps which keys are held now and which were held at the previous step; comparing the two gives "just pressed" and "just released".

| Function | True when | Typical use |
| --- | --- | --- |
| `isDown(k)` | the key is held right now | walk while holding an arrow |
| `wasPressed(k)` | it went down since the previous step | jump, open a menu, shoot once |
| `wasReleased(k)` | it went up since the previous step | variable jump (release early, jump lower) |
| `axis(neg, pos)` | returns -1, 0 or +1 | `axis(Key::Left, Key::Right)` becomes the horizontal direction |

Three details matter:

- **`endStep()` at the end of every update.** It copies the current state into the "previous" one. `run()` calls it after each `update`, not each frame. So a press counts for exactly one update, even if several frames are drawn before it, and is never lost.
- **Engine keys, not SDL keys.** The game uses `atom::Key` (in `Keys.hpp`). The backend translates its native codes into that list, so the same game works with a console backend.
- **`releaseAll()` when focus is lost.** If you hold a key and Alt+Tab away, the system does not report its release. Without this the key would be "stuck" when you come back.

Known limitation: a very quick tap (pressed and released within the same frame, under 1/60 s) is not seen. In practice this almost never happens with a keyboard; if it becomes a problem, events can be queued.

## Logical resolution and integer scaling

The game always draws on an imaginary screen of fixed size, the logical resolution, and the backend enlarges that image to the window using whole multiples only (2x, 3x, 4x). Each game pixel becomes a perfect square of real pixels and pixel art does not blur.

The resolution is chosen per game, in `PlatformConfig::logicalResolution`, using the six agreed presets (in `atom::resolutions`) or any custom size:

| Preset | Size | Aspect | Scale at 1080p | Scale at 1440p |
| --- | --- | --- | --- | --- |
| `Wide320` | 320 × 180 | 16:9 | 6x, full screen | 8x, full screen |
| `Wide480` | 480 × 270 | 16:9 | 4x, full screen | 5x, border left over |
| `Wide640` (default) | 640 × 360 | 16:9 | 3x, full screen | 4x, full screen |
| `Classic320` | 320 × 240 | 4:3 | 4x, border all around | 6x, full height |
| `Classic480` | 480 × 360 | 4:3 | 3x, full height | 4x, full height |
| `Classic640` | 640 × 480 | 4:3 | 2x, border all around | 3x, full height |

Other pieces of `Resolution`:

- `windowScale` (in `PlatformConfig`, default 2) sets the initial window size: 640 × 360 times 2 opens a 1280 × 720 window. The window can be resized; the image is rescaled by whole numbers and centered, with black bars in the leftover space.
- `isWidescreen()` and `isClassic()` tell whether it is 16:9 or 4:3.
- `integerScaleFor(width, height)` computes the largest whole scale that fits an area. SDL already does this for the window; the function exists for games and for backends without that feature, and it is tested.

## SDL3 backend

The backend in `platform/sdl3/` is the only code that includes `<SDL3/SDL.h>`; it implements `Platform` and `Renderer` and exposes everything through `createPlatform()`.

**`Sdl3Platform` (in `Sdl3Platform.cpp`)**

- **Constructor:** calls `SDL_Init(SDL_INIT_VIDEO)`, creates the window and renderer with `SDL_CreateWindowAndRenderer` (size = logical resolution × `windowScale`, resizable), turns on VSync and enables `SDL_SetRenderLogicalPresentation(..., SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)`. That last call is what gives integer scaling with black bars. If anything fails it throws `std::runtime_error` with SDL's message, and `run()` prints the error and returns 1.
- **`pollEvents`:** drains the system event queue. Closing the window returns `false`; a key going down or up becomes `input.setKey(...)`, ignoring the system's auto-repeat; losing focus calls `input.releaseAll()`.
- **Scancodes:** keys are read by physical position (`SDL_SCANCODE_W`), not by the printed letter. WASD stays in the same place on ABNT2, US QWERTY or French AZERTY keyboards.
- **`now`:** `SDL_GetPerformanceCounter() / SDL_GetPerformanceFrequency()`, the system's high-precision clock, in seconds.
- **Destructor:** destroys the renderer and window and calls `SDL_Quit()`, in reverse creation order. Since `Sdl3Platform` lives in a `std::unique_ptr`, this happens automatically when `run()` returns.

**`Sdl3Renderer` (in `Sdl3Renderer.cpp`)** is a thin layer over `SDL_Renderer`: `clear` becomes `SDL_RenderClear`, `fillRect` becomes `SDL_RenderFillRect`, `drawRect` becomes `SDL_RenderRect` and `present` becomes `SDL_RenderPresent`. Coordinates already arrive in logical pixels, so there is no math here. Textures and sprites come in the next step.

A console backend would implement exactly these two classes with its own SDK, and the rest of the engine and the games would not change.

## The move\_square example

A game is a class that derives from `atom::Game` and implements `update` and `render`; `main` only picks the configuration and calls `atom::run()`.

```cpp
int main() {
    atom::PlatformConfig config;
    config.title = "Atom Engine - move the square";
    config.logicalResolution = atom::resolutions::Wide640; // try Classic480 etc.
    config.windowScale = 2;

    MoveSquare game(config.logicalResolution);
    return atom::run(game, config);
}
```

`update` runs 60 times per second:

```cpp
void update(double dt, const atom::Input& input) override {
    if (input.wasPressed(Key::Escape)) quit();

    m_previous = m_position;                        // keep it for interpolation

    atom::Vec2 direction{input.axis(Key::Left, Key::Right) + input.axis(Key::A, Key::D),
                         input.axis(Key::Up, Key::Down) + input.axis(Key::W, Key::S)};
    direction = direction.normalized();             // diagonals are not faster

    m_position += direction * (kSpeed * static_cast<float>(dt));  // 120 px/s
    // ...then clamp the position so the square stays on screen
}
```

- **Speed × dt.** Speed is in pixels per second (120) and is multiplied by the step (1/60 s): 2 pixels per update. Changing the loop's step does not change the game's speed.
- **Normalization.** Holding right and down, the direction would be (1, 1), of length 1.41. Normalizing makes the length 1; otherwise moving diagonally would be 41% faster.
- **`m_previous`.** Before moving, the current position becomes the previous one. That is what `render` interpolates from.

`render` runs once per frame:

```cpp
void render(atom::Renderer& renderer, double alpha) override {
    renderer.clear({24, 26, 33, 255});                              // background
    renderer.drawRect({0, 0, width, height}, {70, 76, 92, 255});    // outline of the logical screen
    const atom::Vec2 drawn = atom::lerp(m_previous, m_position, static_cast<float>(alpha));
    renderer.fillRect({drawn.x, drawn.y, kSize, kSize}, {255, 196, 0, 255});
}
```

The square is drawn between the previous and current positions, in proportion `alpha`. On a 144 Hz monitor this produces in-between positions between updates, so motion does not stutter. `present()` does not appear here because `run()` already calls it after `render`.

## Tests and running on Windows

There are 22 test cases (65 assertions), all passing on GCC 13 and Clang 18 with warnings treated as errors. CI also checks Windows (MSVC) and macOS on every PR.

| File | Cases | What it guarantees |
| --- | --- | --- |
| `tests/core/GameLoopTests.cpp` | 7 | waits for a full step before updating, always passes the same `dt`, renders once per frame with the right `alpha`, caps long frames, ignores negative time, counts steps, fixes invalid arguments |
| `tests/input/InputTests.cpp` | 5 | press and release last one step, a press is not lost between frames, `axis`, `releaseAll` |
| `tests/platform/ResolutionTests.cpp` | 5 | 16:9 and 4:3 presets, 640 × 360 default, integer scale, invalid resolutions |
| `tests/math/VectorTests.cpp` | 4 | `Vec2` arithmetic, normalization, `lerp`, `Rect` edges and center |
| `tests/core/VersionTests.cpp` | 1 | version (already existed) |

The example has no automated test because it needs a window, but it was run with SDL's "offscreen" video driver for 2 seconds and opened and ran without crashing.

To run it on Windows with VS Code (extensions *C/C++* and *CMake Tools*):

1. Open the project folder in VS Code and pick the Visual Studio kit (amd64).
2. In CMake Tools: *Configure*, then *Build* (F7).
3. Pick the `atom_example_move_square` target under *Launch* (play icon in the status bar) and run it. Arrows or WASD move the square, Esc quits.
4. To change the resolution, edit `config.logicalResolution` in `main.cpp` and rebuild.

Tests show up in VS Code's *Testing* panel, or run with `ctest --test-dir build -C Debug` in a terminal.
