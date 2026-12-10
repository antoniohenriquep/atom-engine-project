// Placeholder for the SDL3 backend. The Platform and Renderer interfaces and
// their SDL3 implementation arrive in step 4; for now this file only proves
// that SDL3 is fetched, compiled and linked on every platform.

#include <SDL3/SDL.h>

namespace atom::sdl3 {

int linkedSdlVersion() {
    return SDL_GetVersion();
}

} // namespace atom::sdl3
