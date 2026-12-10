#pragma once

#include "atom/input/Keys.hpp"

#include <array>
#include <cstddef>

namespace atom {

// Keyboard state with edge detection.
//
// The backend calls setKey() whenever a key goes down or up. The game reads:
//   isDown()      - the key is held right now
//   wasPressed()  - the key went down since the previous update step
//   wasReleased() - the key went up since the previous update step
//
// endStep() must be called once at the end of every fixed update step (the
// engine's run() does this for you). That is what makes wasPressed() true for
// exactly one step, no matter how many frames are rendered in between.
class Input {
public:
    void setKey(Key key, bool down) { m_current[index(key)] = down; }

    bool isDown(Key key) const { return m_current[index(key)]; }
    bool wasPressed(Key key) const { return m_current[index(key)] && !m_previous[index(key)]; }
    bool wasReleased(Key key) const { return !m_current[index(key)] && m_previous[index(key)]; }

    // -1, 0 or +1 depending on which of the two keys are held. Handy for
    // movement: axis(Key::Left, Key::Right) gives the horizontal direction.
    float axis(Key negative, Key positive) const {
        return (isDown(positive) ? 1.0f : 0.0f) - (isDown(negative) ? 1.0f : 0.0f);
    }

    void endStep() { m_previous = m_current; }

    // Release every key, e.g. when the window loses focus.
    void releaseAll() { m_current.fill(false); }

private:
    static constexpr std::size_t kKeyCount = static_cast<std::size_t>(Key::Count);
    static constexpr std::size_t index(Key key) { return static_cast<std::size_t>(key); }

    std::array<bool, kKeyCount> m_current{};
    std::array<bool, kKeyCount> m_previous{};
};

} // namespace atom
