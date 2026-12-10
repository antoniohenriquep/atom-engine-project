#include "atom/core/GameLoop.hpp"

#include <doctest/doctest.h>

#include <vector>

using atom::GameLoop;

TEST_CASE("GameLoop runs no update until a full step has accumulated") {
    GameLoop loop(0.1);
    int updates = 0;
    loop.setUpdate([&](double) { ++updates; });

    CHECK(loop.advance(0.05) == 0);
    CHECK(updates == 0);
    CHECK(loop.advance(0.05) == 1);
    CHECK(updates == 1);
}

TEST_CASE("GameLoop always passes the fixed delta to update") {
    GameLoop loop(0.25);
    std::vector<double> deltas;
    loop.setUpdate([&](double dt) { deltas.push_back(dt); });

    loop.advance(0.6);

    REQUIRE(deltas.size() == 2);
    CHECK(deltas[0] == doctest::Approx(0.25));
    CHECK(deltas[1] == doctest::Approx(0.25));
}

TEST_CASE("GameLoop renders exactly once per advance, with alpha in [0, 1)") {
    GameLoop loop(0.1);
    std::vector<double> alphas;
    loop.setRender([&](double alpha) { alphas.push_back(alpha); });

    loop.advance(0.0);
    loop.advance(0.25); // two steps, 0.05 left over
    loop.advance(0.03); // no step, 0.08 left over

    REQUIRE(alphas.size() == 3);
    CHECK(alphas[0] == doctest::Approx(0.0));
    CHECK(alphas[1] == doctest::Approx(0.5));
    CHECK(alphas[2] == doctest::Approx(0.8));
}

TEST_CASE("GameLoop clamps long frames to avoid the spiral of death") {
    GameLoop loop(0.1, 3);
    int updates = 0;
    loop.setUpdate([&](double) { ++updates; });

    // Ten seconds of real time must not turn into 100 updates.
    CHECK(loop.advance(10.0) == 3);
    CHECK(updates == 3);
    CHECK(loop.accumulator() < loop.fixedDelta());
}

TEST_CASE("GameLoop ignores negative frame times") {
    GameLoop loop(0.1);
    CHECK(loop.advance(-1.0) == 0);
    CHECK(loop.accumulator() == doctest::Approx(0.0));
}

TEST_CASE("GameLoop counts every step it runs") {
    GameLoop loop(0.1);
    loop.advance(0.35);
    loop.advance(0.1);
    CHECK(loop.totalSteps() == 4);
}

TEST_CASE("GameLoop falls back to safe settings for invalid arguments") {
    GameLoop loop(0.0, 0);
    CHECK(loop.fixedDelta() == doctest::Approx(GameLoop::kDefaultFixedDelta));
    CHECK(loop.maxStepsPerFrame() == 1);
}
