#pragma once

namespace atom {

// Size of the logical screen, in pixels. The game draws at this size and the
// backend scales it up to the window by a whole number (2x, 3x, ...), so pixel
// art stays sharp. Any width and height work; the presets below are the
// recommended ones.
struct Resolution {
    int width = 640;
    int height = 360;

    constexpr bool operator==(const Resolution&) const = default;

    constexpr bool isValid() const { return width > 0 && height > 0; }
    constexpr bool isWidescreen() const { return width * 9 == height * 16; }   // 16:9
    constexpr bool isClassic() const { return width * 3 == height * 4; }       // 4:3

    // Largest whole-number scale at which this resolution fits inside an
    // area of the given size. Never less than 1.
    constexpr int integerScaleFor(int areaWidth, int areaHeight) const {
        if (!isValid()) {
            return 1;
        }
        const int sx = areaWidth / width;
        const int sy = areaHeight / height;
        const int s = sx < sy ? sx : sy;
        return s < 1 ? 1 : s;
    }
};

namespace resolutions {

// 16:9 (widescreen). Fill 720p, 1080p, 1440p and 4K screens without bars
// whenever the scale divides evenly.
inline constexpr Resolution Wide320{320, 180};
inline constexpr Resolution Wide480{480, 270};
inline constexpr Resolution Wide640{640, 360};

// 4:3 (classic). On a widescreen monitor they get black bars on the sides.
inline constexpr Resolution Classic320{320, 240};
inline constexpr Resolution Classic480{480, 360};
inline constexpr Resolution Classic640{640, 480};

inline constexpr Resolution Default = Wide640;

} // namespace resolutions

} // namespace atom
