#pragma once

namespace atom {

// Platform-independent key codes. Each backend translates its native key
// codes into these, so game code never depends on SDL (or a console SDK).
enum class Key {
    Unknown = 0,
    Left,
    Right,
    Up,
    Down,
    W,
    A,
    S,
    D,
    Z,
    X,
    C,
    Space,
    Enter,
    Escape,
    Count // number of keys; keep last
};

} // namespace atom
