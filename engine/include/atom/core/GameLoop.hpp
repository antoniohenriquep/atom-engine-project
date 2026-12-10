#pragma once

#include <functional>

namespace atom {

// Fixed timestep game loop, as described in Glenn Fiedler's "Fix Your Timestep!".
//
// The simulation always advances in steps of exactly `fixedDelta` seconds, so
// movement and physics behave the same on a 30 Hz laptop and a 240 Hz monitor.
// Rendering happens once per frame and receives `alpha` in [0, 1): how far we
// are between the last simulated step and the next one, used to interpolate
// positions so motion looks smooth even when steps and frames do not line up.
//
// The loop does not read any clock itself: the caller passes the real time
// that elapsed since the previous frame. That keeps it platform independent
// and easy to test.
class GameLoop {
public:
    using UpdateFn = std::function<void(double dt)>;
    using RenderFn = std::function<void(double alpha)>;

    static constexpr double kDefaultFixedDelta = 1.0 / 60.0;
    static constexpr int kDefaultMaxStepsPerFrame = 5;

    explicit GameLoop(double fixedDelta = kDefaultFixedDelta, int maxStepsPerFrame = kDefaultMaxStepsPerFrame);

    void setUpdate(UpdateFn fn) { m_update = std::move(fn); }
    void setRender(RenderFn fn) { m_render = std::move(fn); }

    // Advance by `frameTime` seconds of real time: runs zero or more fixed
    // updates, then exactly one render. Returns how many updates ran.
    int advance(double frameTime);

    double fixedDelta() const { return m_fixedDelta; }
    int maxStepsPerFrame() const { return m_maxStepsPerFrame; }
    double accumulator() const { return m_accumulator; }
    unsigned long long totalSteps() const { return m_totalSteps; }

private:
    double m_fixedDelta;
    int m_maxStepsPerFrame;
    double m_accumulator = 0.0;
    unsigned long long m_totalSteps = 0;
    UpdateFn m_update;
    RenderFn m_render;
};

} // namespace atom
