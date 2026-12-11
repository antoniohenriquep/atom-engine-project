#include "atom/graphics/SpriteSheet.hpp"

#include <doctest/doctest.h>

using atom::Rect;
using atom::SpriteSheet;

TEST_CASE("SpriteSheet describes a grid of frames") {
    const SpriteSheet sheet(16, 24, 3, 2);
    CHECK(sheet.frameWidth() == 16);
    CHECK(sheet.frameHeight() == 24);
    CHECK(sheet.columns() == 3);
    CHECK(sheet.rows() == 2);
    CHECK(sheet.frameCount() == 6);
}

TEST_CASE("SpriteSheet numbers frames left to right, top to bottom") {
    const SpriteSheet sheet(16, 16, 3, 2);
    CHECK(sheet.frame(0) == Rect{0, 0, 16, 16});
    CHECK(sheet.frame(1) == Rect{16, 0, 16, 16});
    CHECK(sheet.frame(2) == Rect{32, 0, 16, 16});
    CHECK(sheet.frame(3) == Rect{0, 16, 16, 16});
    CHECK(sheet.frame(5) == Rect{32, 16, 16, 16});
}

TEST_CASE("SpriteSheet frame by column and row") {
    const SpriteSheet sheet(16, 16, 3, 2);
    CHECK(sheet.frame(2, 1) == sheet.frame(5));
    CHECK(sheet.frame(0, 1) == Rect{0, 16, 16, 16});
}

TEST_CASE("SpriteSheet supports frames that are not square") {
    const SpriteSheet sheet(16, 24, 4, 1);
    CHECK(sheet.frame(3) == Rect{48, 0, 16, 24});
}

TEST_CASE("SpriteSheet clamps out of range frames") {
    const SpriteSheet sheet(16, 16, 3, 1);
    CHECK(sheet.frame(-1) == sheet.frame(0));
    CHECK(sheet.frame(99) == sheet.frame(2));
    CHECK(sheet.frame(7, -3) == sheet.frame(2, 0));
}

TEST_CASE("SpriteSheet::fromImageSize counts whole frames only") {
    // 50 x 40 image with 16 x 16 frames: 3 columns (48 px) and 2 rows (32 px).
    const SpriteSheet sheet = SpriteSheet::fromImageSize(50, 40, 16, 16);
    CHECK(sheet.columns() == 3);
    CHECK(sheet.rows() == 2);
    CHECK(sheet.frame(5) == Rect{32, 16, 16, 16});
}

TEST_CASE("SpriteSheet with invalid sizes has no frames") {
    CHECK(SpriteSheet().frameCount() == 0);
    CHECK(SpriteSheet(0, 16, 3, 1).frameCount() == 0);
    CHECK(SpriteSheet(16, 16, 0, 1).frameCount() == 0);
    CHECK(SpriteSheet(16, 16, 3, 1).frameCount() == 3);
    CHECK(SpriteSheet::fromImageSize(8, 8, 16, 16).frameCount() == 0); // image smaller than a frame
    CHECK(SpriteSheet::fromImageSize(48, 16, 0, 16).frameCount() == 0);
    CHECK(SpriteSheet().frame(0) == Rect{});
}
