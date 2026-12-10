#include "atom/core/GameLoop.hpp"

#include <algorithm>

namespace atom {

GameLoop::GameLoop(double fixedDelta, int maxStepsPerFrame)
    : m_fixedDelta(fixedDelta > 0.0 ? fixedDelta : kDefaultFixedDelta),
      m_maxStepsPerFrame(std::max(maxStepsPerFrame, 1)) {}

int GameLoop::advance(double frameTime) {
    // A very long frame (a breakpoint, dragging the window, a slow disk) would
    // otherwise make the loop run hundreds of updates to catch up, which makes
    // the next frame long too: the "spiral of death". Clamp it instead; the
    // game simply runs in slow motion for that moment.
    const double maxFrameTime = m_fixedDelta * m_maxStepsPerFrame;
    m_accumulator += std::clamp(frameTime, 0.0, maxFrameTime);

    int steps = 0;
    while (m_accumulator >= m_fixedDelta && steps < m_maxStepsPerFrame) {
        if (m_update) {
            m_update(m_fixedDelta);
        }
        m_accumulator -= m_fixedDelta;
        ++steps;
        ++m_totalSteps;
    }

    if (m_render) {
        m_render(m_accumulator / m_fixedDelta);
    }
    return steps;
}

} // namespace atom
