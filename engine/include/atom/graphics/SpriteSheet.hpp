#pragma once

#include "atom/math/Rect.hpp"

namespace atom {

// Splits an image into a grid of frames that all have the same size.
//
// Frames are numbered left to right, top to bottom, starting at 0:
//
//   +---+---+---+
//   | 0 | 1 | 2 |
//   +---+---+---+
//   | 3 | 4 | 5 |
//   +---+---+---+
//
// SpriteSheet only does the arithmetic (which rectangle of the image is frame
// N); it does not know about textures.
class SpriteSheet {
public:
    SpriteSheet() = default;

    // A grid of `columns` x `rows` frames of frameWidth x frameHeight pixels.
    // Describing the layout up front (instead of reading it from the loaded
    // image) means the frames keep their size even if the image failed to
    // load, so the missing texture box is drawn at the right size.
    SpriteSheet(int frameWidth, int frameHeight, int columns, int rows);

    // Fit as many whole frames as possible in an image of the given size.
    // Leftover pixels on the right or at the bottom are ignored.
    static SpriteSheet fromImageSize(int imageWidth, int imageHeight, int frameWidth, int frameHeight);

    int frameWidth() const { return m_frameWidth; }
    int frameHeight() const { return m_frameHeight; }
    int columns() const { return m_columns; }
    int rows() const { return m_rows; }
    int frameCount() const { return m_columns * m_rows; }

    // Rectangle of frame `index`, in image pixels. An index outside
    // [0, frameCount()) is clamped to the nearest valid frame. A sheet with no
    // frames returns an empty rectangle.
    Rect frame(int index) const;

    // Rectangle of the frame at (column, row). Both are clamped like above.
    Rect frame(int column, int row) const;

private:
    int m_frameWidth = 0;
    int m_frameHeight = 0;
    int m_columns = 0;
    int m_rows = 0;
};

} // namespace atom
