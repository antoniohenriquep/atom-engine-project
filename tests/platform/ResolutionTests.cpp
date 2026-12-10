#include "atom/platform/Resolution.hpp"

#include <doctest/doctest.h>

namespace res = atom::resolutions;

TEST_CASE("16:9 presets are widescreen") {
    CHECK(res::Wide320.isWidescreen());
    CHECK(res::Wide480.isWidescreen());
    CHECK(res::Wide640.isWidescreen());
    CHECK_FALSE(res::Wide640.isClassic());
}

TEST_CASE("4:3 presets are classic") {
    CHECK(res::Classic320.isClassic());
    CHECK(res::Classic480.isClassic());
    CHECK(res::Classic640.isClassic());
    CHECK_FALSE(res::Classic480.isWidescreen());
}

TEST_CASE("The default resolution is 640x360") {
    CHECK(res::Default == atom::Resolution{640, 360});
}

TEST_CASE("integerScaleFor picks the largest whole scale that fits") {
    CHECK(res::Wide640.integerScaleFor(1920, 1080) == 3);
    CHECK(res::Wide640.integerScaleFor(2560, 1440) == 4);
    CHECK(res::Wide480.integerScaleFor(2560, 1440) == 5);
    CHECK(res::Classic480.integerScaleFor(1920, 1080) == 3);
    CHECK(res::Wide320.integerScaleFor(100, 100) == 1);
}

TEST_CASE("Invalid resolutions are detected") {
    CHECK_FALSE(atom::Resolution{0, 180}.isValid());
    CHECK_FALSE(atom::Resolution{320, -1}.isValid());
    CHECK(atom::Resolution{0, 0}.integerScaleFor(1920, 1080) == 1);
}
