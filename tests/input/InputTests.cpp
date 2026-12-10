#include "atom/input/Input.hpp"

#include <doctest/doctest.h>

using atom::Input;
using atom::Key;

TEST_CASE("Input reports a press for exactly one step") {
    Input input;
    input.setKey(Key::Space, true);

    CHECK(input.isDown(Key::Space));
    CHECK(input.wasPressed(Key::Space));

    input.endStep();
    CHECK(input.isDown(Key::Space));
    CHECK_FALSE(input.wasPressed(Key::Space));
}

TEST_CASE("Input reports a release for exactly one step") {
    Input input;
    input.setKey(Key::Z, true);
    input.endStep();
    input.setKey(Key::Z, false);

    CHECK_FALSE(input.isDown(Key::Z));
    CHECK(input.wasReleased(Key::Z));

    input.endStep();
    CHECK_FALSE(input.wasReleased(Key::Z));
}

TEST_CASE("Input keeps a press until a step consumes it") {
    // Several frames can render before the next update step; the press must
    // still be visible when that step runs.
    Input input;
    input.setKey(Key::Enter, true);
    CHECK(input.wasPressed(Key::Enter));
    CHECK(input.wasPressed(Key::Enter));
}

TEST_CASE("Input axis combines two opposite keys") {
    Input input;
    CHECK(input.axis(Key::Left, Key::Right) == 0.0f);

    input.setKey(Key::Right, true);
    CHECK(input.axis(Key::Left, Key::Right) == 1.0f);

    input.setKey(Key::Left, true);
    CHECK(input.axis(Key::Left, Key::Right) == 0.0f);

    input.setKey(Key::Right, false);
    CHECK(input.axis(Key::Left, Key::Right) == -1.0f);
}

TEST_CASE("Input releaseAll lets go of every key") {
    Input input;
    input.setKey(Key::A, true);
    input.setKey(Key::D, true);
    input.releaseAll();
    CHECK_FALSE(input.isDown(Key::A));
    CHECK_FALSE(input.isDown(Key::D));
}
