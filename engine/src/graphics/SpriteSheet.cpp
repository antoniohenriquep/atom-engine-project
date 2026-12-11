#include "atom/graphics/SpriteSheet.hpp"

#include <algorithm>

namespace atom {

SpriteSheet::SpriteSheet(int frameWidth, int frameHeight, int columns, int rows) {
    if (frameWidth <= 0 || frameHeight <= 0 || columns <= 0 || rows <= 0) {
        return; // no frames
    }
    m_frameWidth = frameWidth;
    m_frameHeight = frameHeight;
    m_columns = columns;
    m_rows = rows;
}

SpriteSheet SpriteSheet::fromImageSize(int imageWidth, int imageHeight, int frameWidth, int frameHeight) {
    if (frameWidth <= 0 || frameHeight <= 0) {
        return {};
    }
    // Integer division drops the leftover pixels that do not fill a frame.
    return {frameWidth, frameHeight, imageWidth / frameWidth, imageHeight / frameHeight};
}

Rect SpriteSheet::frame(int index) const {
    if (frameCount() == 0) {
        return {};
    }
    index = std::clamp(index, 0, frameCount() - 1);
    return frame(index % m_columns, index / m_columns);
}

Rect SpriteSheet::frame(int column, int row) const {
    if (frameCount() == 0) {
        return {};
    }
    column = std::clamp(column, 0, m_columns - 1);
    row = std::clamp(row, 0, m_rows - 1);
    return {static_cast<float>(column * m_frameWidth), static_cast<float>(row * m_frameHeight),
            static_cast<float>(m_frameWidth), static_cast<float>(m_frameHeight)};
}

} // namespace atom
