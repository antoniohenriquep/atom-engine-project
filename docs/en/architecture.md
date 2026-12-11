# Atom Engine: architecture plan

_Last updated: 2026-12-10_

## Overview

Atom Engine is split in two parts: a **core** in pure C++20 that knows nothing about any operating system, and a **platform backend** that maps windowing, drawing, input and time onto the real system. A game only talks to the core and to the platform interfaces, never to SDL directly.

Principles behind the choices:

- **Simple before generic.** Each module solves the platformer and top-down case, with no ECS or scripting at first.
- **The core is testable without a window.** Game loop, tilemap and collision run in unit tests, with no SDL and no GPU.
- **The platform is swappable at build time.** CMake picks the backend; a console backend can live in a private repository without changing a single line of the core.
- **Code meant to be read.** Comments explain why each technique is used (fixed timestep, per-axis collision resolution), since the goal is learning.

## Folder layout

Each top-level folder has a single role, and only `platform/` may include SDL headers.

```
atom-engine-project/
├── engine/                  core, pure C++20 (no SDL)
│   ├── include/atom/        public API, included by games
│   │   ├── core/            GameLoop, basic types
│   │   ├── math/            Vec2, Rect, Color
│   │   ├── graphics/        Renderer (interface), Sprite, Camera2D
│   │   ├── input/           Input, Key
│   │   ├── world/           Tilemap
│   │   ├── physics/         AABB collision
│   │   └── platform/        Platform (interface)
│   └── src/                 core implementation
├── platform/
│   └── sdl3/                public backend (the only place with SDL)
├── examples/
│   └── platformer/          playable example game
├── tests/                   core unit tests
├── cmake/                   CMake helper functions
├── docs/                    this architecture and guides
└── .github/workflows/       CI
```

Headers live under `include/atom/...`, so a game writes `#include <atom/world/Tilemap.hpp>` and everything lives in the `atom` namespace.

## Platform layer

Everything that depends on the system sits behind two abstract interfaces, `Platform` and `Renderer`. Each backend implements both and provides a single factory function, `createPlatform()`.

```mermaid
flowchart TD
    game["Your game (examples/)<br/>uses only the public API &lt;atom/...&gt;"]
    subgraph core["atom core (engine/) · pure C++20, no SDL"]
        mods["core · math · graphics · input · world · physics"]
        ifs["Platform and Renderer interfaces<br/>createPlatform()"]
    end
    sdl["platform/sdl3/<br/>public, in this repository"]
    sdllib["SDL3 library (downloaded by CMake)"]
    subgraph priv["Outside the public repository"]
        console["Console backend<br/>plugged in via ATOM_PLATFORM_DIR"]
        sdk["Console SDK (under NDA)"]
    end
    game --> core
    sdl -- implements --> ifs
    console -- implements --> ifs
    sdl --> sdllib
    console --> sdk
```

The "implements" arrows point at the interfaces: the core never calls a backend by name, and switching backends only changes what CMake builds.

| Interface | Responsibility | What the SDL3 backend uses |
| --- | --- | --- |
| `Platform` | create the window, read system events, monotonic clock | `SDL_CreateWindow`, `SDL_PollEvent`, `SDL_GetPerformanceCounter` |
| `Renderer` | clear and present the screen, create textures, draw sprites and rectangles, apply the camera | `SDL_Renderer`, `SDL_RenderTexture` |
| `Input` (concrete core class) | keep track of held keys and detect "pressed" and "released" | the backend only translates `SDL_Scancode` into `atom::Key` |

The game renders at a **fixed logical resolution** (chosen per game: 16:9, 4:3 or any other size; 4:3 on a widescreen monitor leaves black bars on the sides) and the backend scales it to the window by a whole number, which keeps pixel art sharp.

### Private console backends

CMake selects the backend with the `ATOM_PLATFORM` option:

- `SDL3` (default): uses `platform/sdl3/` from this repository.
- `EXTERNAL`: uses the folder given in `ATOM_PLATFORM_DIR`, which can be in a private repository. That folder only needs a `CMakeLists.txt` defining the `atom_platform` target that implements the same interfaces.

```
cmake -B build -DATOM_PLATFORM=EXTERNAL -DATOM_PLATFORM_DIR=../atom-platform-console
```

This way no code or header from an NDA-protected SDK ever enters the public repository, and the core needs no per-platform `#ifdef`.

## Core modules

The core has six small modules, each with one responsibility and none depending on SDL.

| Module | Main types | What it does |
| --- | --- | --- |
| `core` | `GameLoop` | advances the simulation in fixed steps and calls rendering once per frame |
| `math` | `Vec2`, `Rect`, `Color` | 2D vectors, axis-aligned rectangles (x, y at the top-left corner, y grows downwards) |
| `graphics` | `Renderer`, `TextureHandle`, `Sprite`, `SpriteSheet`, `Camera2D` | describes what to draw; the backend does it |
| `input` | `Input`, `Key` | keyboard state with `isDown`, `wasPressed`, `wasReleased` and `axis(left, right)` |
| `world` | `Tilemap` | tile grid loaded from text (`.` empty, `1` to `9` tiles, letters as markers, e.g. `P` for the player spawn) |
| `physics` | `intersects`, `moveAndCollide` | AABB collision between rectangles and against the tilemap, resolving X then Y so bodies slide along walls and floors |

Images are loaded as PNG with `SDL_LoadPNG`, built into SDL since 3.4, so no extra library is needed. (The first version of this plan said BMP only; step 4.2 changed that.)

Left out of this first version: audio, sprite animation, entities (ECS), UI and gamepads. Each comes later as its own step.

## Frame flow

The simulation always advances in steps of exactly 1/60 s, whatever the frame rate, which keeps physics predictable; drawing happens once per frame.

```mermaid
flowchart LR
    ev["Read events<br/>pollEvents → Input"] --> t["Add elapsed time<br/>accumulator += dt"]
    t --> q{"accumulator<br/>≥ 1/60 s?"}
    q -- yes --> up["Update 1/60 s<br/>input, physics, collision<br/>accumulator -= 1/60"]
    up -- check again --> q
    q -- no --> r["Draw<br/>render(alpha)"]
    r --> p["Present the screen"]
    p -- next frame --> ev
```

The real time of each frame goes into an accumulator. While it holds at least 1/60 s, the game runs one update step and subtracts that time. What is left becomes `alpha` (between 0 and 1), used to interpolate positions when drawing so motion does not stutter. A very long frame (a breakpoint, a dragged window) runs at most 5 steps, so the game does not try to catch up forever.

## Build, tests and CI

The build uses CMake 3.24+ and downloads its dependencies on its own, so `cmake -B build && cmake --build build` is enough on any system.

| Item | Choice | Why |
| --- | --- | --- |
| SDL3 | `FetchContent`, pinned version (`release-3.4.x`), linked statically | nobody has to install SDL; the `ATOM_USE_SYSTEM_SDL3` option uses the system one |
| Tests | doctest via `FetchContent`, run with `ctest` | a single header, simple syntax for learners |
| Warnings | `-Wall -Wextra -Wpedantic` (GCC/Clang) and `/W4` (MSVC), errors in CI | catches bugs early without blocking local builds |
| CI | GitHub Actions, matrix `ubuntu-latest`, `windows-latest`, `macos-latest` | builds everything and runs the tests on every PR |

Tests cover only the core (game loop, tilemap, collision), which opens no window. That is why CI runs headless, and the playable example is built but not run.

## Decisions

Decisions approved on 2026-12-10.

- [x] **C++20** rather than C++17: gives defaulted `operator==`, `std::span` and simple concepts at no cost to whoever builds it.
- [x] **`atom` namespace and prefix**: `atom::Tilemap`, `<atom/...>`, `ATOM_*` options in CMake.
- [x] **Code language**: names and comments in English (the norm in open projects), documentation in Portuguese and English (README and docs/ kept in both languages).
- [x] **Naming style**: types in `PascalCase`, functions and variables in `camelCase`, members prefixed with `m_`.
- [x] **Logical resolution configurable per game**, with 16:9 presets (320 × 180, 480 × 270 and 640 × 360, the default) and 4:3 presets (320 × 240, 480 × 360 and 640 × 480) or any custom size, always scaled to the window by a whole number.
- [x] **Fixed timestep of 1/60 s**, at most 5 steps per frame to avoid the "spiral of death" when the game stalls.
- [x] **No ECS in the first version**: the example uses plain structs; an entity system comes later if needed.
