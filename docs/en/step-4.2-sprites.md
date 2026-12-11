# Step 4.2 explained: sprites

_Last updated: 2026-12-10_

## Summary

The engine now loads PNG images and draws parts of them on screen. The square in the `move_square` example became a 16 × 16 pixel art character that faces the direction it walks. It builds with no warnings on GCC 13 and Clang 18 and all 35 tests pass (13 new).

| File | Layer | What it has |
| --- | --- | --- |
| `engine/include/atom/graphics/Texture.hpp` | core | `TextureHandle` and `Flip` |
| `engine/include/atom/graphics/Renderer.hpp` | core (interface) | gained `loadTexture`, `textureSize`, `destroyTexture`, `drawTexture` |
| `engine/include/atom/graphics/SpriteSheet.hpp` + `src/graphics/SpriteSheet.cpp` | core | splits an image into equal frames |
| `engine/include/atom/graphics/Sprite.hpp` + `src/graphics/Sprite.cpp` | core | `Sprite` and `drawSprite()` |
| `engine/include/atom/core/Game.hpp` + `src/app/Run.cpp` | application | `start()` now receives the `Renderer` |
| `platform/sdl3/src/Sdl3Renderer.hpp` + `.cpp` | SDL3 backend | loads PNG files and draws textures |
| `cmake/AtomAssets.cmake` | build | `atom_copy_assets()`: copies the assets folder next to the executable |
| `examples/move_square/assets/hero.png` | example | the character: 3 frames of 16 × 16 |
| `examples/move_square/main.cpp` | example | the walking character |
| `tests/graphics/...` | tests | `SpriteSheet`, `drawSprite` and a fake `Renderer` |

The branch has one commit per part, in the order they were built, and each commit builds and passes the tests on its own.

## New concepts

- **Surface:** the decoded image, with its pixels in CPU memory (RAM).
- **Texture:** the image already uploaded to the GPU, ready to be drawn quickly. The `Renderer` creates and keeps textures.
- **Handle:** a number that identifies a texture. The game only keeps that number.
- **Sprite sheet:** one image with several frames of the same size side by side. One file instead of one per pose.
- **Sprite:** "draw this part of this texture, mirrored or not".

The path of an image, from disk to screen:

```mermaid
flowchart LR
    png["hero.png<br/>on disk"] -- "SDL_LoadPNG" --> surf["SDL_Surface<br/>pixels in RAM"]
    surf -- "SDL_CreateTextureFromSurface" --> tex["SDL_Texture<br/>on the GPU"]
    tex -- "stored in the Sdl3Renderer map" --> handle["TextureHandle{1}<br/>what the game gets"]
    handle -- "drawSprite → drawTexture" --> screen["screen"]
```

## TextureHandle: a number instead of a pointer

```cpp
struct TextureHandle {
    std::uint32_t id = 0;
    constexpr bool isValid() const { return id != 0; }
};
```

The core cannot know about `SDL_Texture`, or it would stop building without SDL (and a console backend would use a different type). So the `Renderer` hands out only a number, and the backend keeps a `number → SDL_Texture*` map. Number 0 means "no texture": it is the value of an empty handle and what `loadTexture()` returns when it fails.

A bonus: a handle to a texture that was already destroyed does not point to freed memory. The backend simply does not find the number and draws nothing.

`Flip` says whether the image is mirrored horizontally, vertically or both. Drawing the character facing right and mirroring it for the left saves half the art.

## SpriteSheet: which rectangle is frame N

Frames are numbered left to right and top to bottom, starting at 0:

```
+---+---+---+
| 0 | 1 | 2 |
+---+---+---+
| 3 | 4 | 5 |
+---+---+---+
```

Frame N is in column `N % columns` and row `N / columns`, and its rectangle starts at `(column × width, row × height)`. That is all: `SpriteSheet` knows nothing about textures, so it can be tested without a window.

There are two ways to create one:

- `SpriteSheet(16, 16, 3, 1)`: 16 × 16 frames, 3 columns, 1 row. This is what the example uses.
- `SpriteSheet::fromImageSize(48, 16, 16, 16)`: works out columns and rows from the image size, ignoring leftovers that do not make a whole frame.

The first one is recommended because it does not depend on the image having loaded. If the PNG is missing, the frames are still 16 × 16 and the magenta box (below) shows up at the right size. With the second one, a missing image would have size 0 and nothing would show.

Asking for a frame out of range (−1, 99) returns the nearest valid frame instead of reading garbage.

## Sprite and drawSprite

```cpp
struct Sprite {
    TextureHandle texture;
    Rect source; // part of the image, in image pixels
    Flip flip;
};

void drawSprite(Renderer& renderer, const Sprite& sprite, Vec2 position);
```

`Sprite` is plain data, cheap to copy; the example builds a new one every frame. `drawSprite` draws the sprite at its original size with its top-left corner at `position`, and does two extra things:

1. **Rounds the position to a whole logical pixel.** With interpolation the position is almost always fractional (100.37, for example). Pixel art drawn "between pixels" wobbles or looks blurry; rounding puts every pixel of the art exactly on a pixel of the logical screen.
2. **Shows a magenta box if the texture did not load.** The game keeps running and the mistake is obvious on screen, besides the message in the console. Magenta is the "missing texture" convention in many engines because it almost never appears in real art.

This logic lives in the core, not in the backend, so it works the same for every backend and can be tested.

## Textures in the SDL3 backend

This is the only part that uses SDL. `Sdl3Renderer::loadTexture` does:

1. **Resolves the path.** Relative paths start at the executable's folder (`SDL_GetBasePath()`), not at the "current folder", which changes depending on how the game is started (double click, terminal, VS Code). So `"assets/hero.png"` always works.
2. **`SDL_LoadPNG`** reads and decodes the file into a surface. PNG support arrived in SDL 3.4, so we do not need the SDL_image library.
3. **`SDL_CreateTextureFromSurface`** uploads the pixels to the GPU. The surface is released right after.
4. **Nearest filtering** (`SDL_SCALEMODE_NEAREST`): when scaling up, each pixel becomes a solid block instead of being blended with its neighbors. This is what keeps pixel art sharp.
5. **Transparency** (`SDL_BLENDMODE_BLEND`): uses the PNG's alpha channel, so the character's background does not show.
6. Stores the texture in the map under the next free number and returns the handle.

`drawTexture` looks the number up in the map and calls `SDL_RenderTextureRotated` with angle 0. The name is misleading: it is the SDL function that accepts mirroring, and with angle 0 nothing rotates.

**Who releases textures:** the `Sdl3Renderer` destructor destroys all of them. Order matters, because a texture must be destroyed before the `SDL_Renderer` that created it, and `Sdl3Platform` already destroys the `Sdl3Renderer` first. `destroyTexture()` exists to release one earlier, for example when a game changes levels.

Builds using `ATOM_USE_SYSTEM_SDL3` now need SDL 3.4 or newer; CMake checks it.

## Game::start receives the Renderer

```cpp
virtual void start(Renderer& renderer) {}
```

Loading a texture needs a `Renderer`, which only exists once the window is open. `start()` was already called at that moment, so it now receives the `Renderer`. It is the right place to load the game's assets.

## Assets in the build

The executable looks for `assets/hero.png` in its own folder, so the `assets` folder has to sit next to it. The `atom_copy_assets()` function in `cmake/AtomAssets.cmake` copies it on every build:

```cmake
atom_copy_assets(atom_example_move_square ${CMAKE_CURRENT_SOURCE_DIR}/move_square/assets)
```

It creates a helper target that runs `cmake -E copy_directory`, and the example depends on it. That is why editing the PNG and pressing F7 refreshes the copy even without code changes. A game of your own uses the same line with its own target name.

## The example

`hero.png` is 48 × 16 pixels with 3 frames: facing down (0), facing up (1) and facing right (2). The art was made for this repository and uses the same MIT license.

After working out the movement direction, `updateFacing` picks the frame:

- moving sideways: frame 2, mirrored when going left;
- only up: frame 1; only down: frame 0;
- standing still: keeps the last one.

In `render`, the example builds the `Sprite` with the current frame and calls `drawSprite` with the interpolated position.

## Tests and running it

There are 35 test cases (108 assertions). The 13 new ones:

| File | Cases | What they check |
| --- | --- | --- |
| `tests/graphics/SpriteSheetTests.cpp` | 7 | frame grid, numbering, column and row, non-square frames, clamping, `fromImageSize`, invalid sizes |
| `tests/graphics/SpriteTests.cpp` | 6 | handle 0 is invalid, source and destination rectangles, position rounding, mirroring, magenta box, sprite from a `SpriteSheet` |

The `drawSprite` tests use `FakeRenderer` (`tests/graphics/FakeRenderer.hpp`): a `Renderer` that draws nothing and only records the calls. The test can check "asked to draw this part, at this place, mirrored" without opening a window. That is the payoff of the core talking to an interface.

PNG loading itself has no automated test because it needs a GPU. It was checked by running the example on a virtual screen: the character shows up, and without `hero.png` the magenta box appears with the message `atom: could not load texture 'assets/hero.png'` in the console.

To run it on Windows, it is the same as in step 4.1: F7 to build, `atom_example_move_square` as the target and Shift+F5. To see the magenta box, rename `build/.../assets/hero.png` and run it again.

## Decisions in this step

- [x] **PNG straight from SDL 3.4** (`SDL_LoadPNG`), no SDL_image. The original plan said "BMP only"; SDL 3.4 made that unnecessary.
- [x] **Nearest filtering** by default for every texture.
- [x] **Position rounded** to a whole logical pixel in `drawSprite`.
- [x] **Missing texture** becomes a magenta box and a console message, without crashing the game.
- [x] **Textures belong to the `Renderer`**; `destroyTexture()` is optional.
- [x] **No animation yet**: the example switches frames by direction. Time-based animation comes as its own step.

## What comes next

Step 4.3 is the tilemap: a grid of tiles read from a text file and drawn with the same `SpriteSheet`, together with a camera for maps larger than the screen.
