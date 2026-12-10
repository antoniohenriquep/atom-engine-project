#include "atom/math/Rect.hpp"
#include "atom/math/Vec2.hpp"

#include <doctest/doctest.h>

using atom::Rect;
using atom::Vec2;

TEST_CASE("Vec2 arithmetic") {
    CHECK(Vec2{1, 2} + Vec2{3, 4} == Vec2{4, 6});
    CHECK(Vec2{5, 5} - Vec2{2, 1} == Vec2{3, 4});
    CHECK(Vec2{1, -2} * 3.0f == Vec2{3, -6});
    CHECK(Vec2{3, 4}.length() == doctest::Approx(5.0f));
}

TEST_CASE("Vec2 normalized keeps direction and has length 1") {
    const Vec2 n = Vec2{3, 4}.normalized();
    CHECK(n.x == doctest::Approx(0.6f));
    CHECK(n.y == doctest::Approx(0.8f));
    CHECK(Vec2{}.normalized() == Vec2{});
}

TEST_CASE("lerp interpolates between two points") {
    CHECK(atom::lerp(Vec2{0, 0}, Vec2{10, 20}, 0.0f) == Vec2{0, 0});
    CHECK(atom::lerp(Vec2{0, 0}, Vec2{10, 20}, 0.5f) == Vec2{5, 10});
    CHECK(atom::lerp(Vec2{0, 0}, Vec2{10, 20}, 1.0f) == Vec2{10, 20});
}

TEST_CASE("Rect edges and center") {
    const Rect r{10, 20, 30, 40};
    CHECK(r.right() == 40.0f);
    CHECK(r.bottom() == 60.0f);
    CHECK(r.center() == Vec2{25, 40});
}
