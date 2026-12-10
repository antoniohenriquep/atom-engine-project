#pragma once

// Platform abstraction layer.
//
// The engine core and games only ever talk to these interfaces. Every backend
// (SDL3 in this repository, private console backends elsewhere) implements
// Platform and Renderer and provides createPlatform(). Nothing outside
// platform/<backend>/ may include backend headers.

#include "atom/graphics/Renderer.hpp"
#include "atom/input/Input.hpp"
#include "atom/platform/Resolution.hpp"

#include <memory>
#include <string>

namespace atom {

struct PlatformConfig {
    std::string title = "Atom Engine";

    // Resolution the game draws at. See atom::resolutions for presets.
    Resolution logicalResolution = resolutions::Default;

    // Initial window size as a multiple of the logical resolution
    // (640x360 at scale 2 opens a 1280x720 window). The window can still be
    // resized; the picture is rescaled by whole numbers and centered.
    int windowScale = 2;

    // Wait for the monitor refresh before showing each frame (no tearing).
    bool vsync = true;
};

class Platform {
public:
    virtual ~Platform() = default;

    // Process pending OS events (keyboard, window close...) and update
    // `input`. Returns false when the user asked to close the window.
    virtual bool pollEvents(Input& input) = 0;

    // Monotonic time in seconds. Only differences between calls matter.
    virtual double now() const = 0;

    virtual Renderer& renderer() = 0;
};

// Implemented by the backend selected in CMake (ATOM_PLATFORM).
// Throws std::runtime_error if the window cannot be created.
std::unique_ptr<Platform> createPlatform(const PlatformConfig& config);

} // namespace atom
