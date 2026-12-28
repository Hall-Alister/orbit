#include "SimulationClock.h"

#include <algorithm>
#include <cmath>

namespace orbit::core {

SimulationClock::SimulationClock(
    double fixedStepSeconds,
    double maximumFrameSeconds,
    std::uint32_t maximumStepsPerFrame
) noexcept
    : fixedStepSeconds_(
          std::isfinite(fixedStepSeconds) && fixedStepSeconds > 0.0
              ? fixedStepSeconds
              : DefaultFixedStepSeconds)
    , maximumFrameSeconds_(
          std::isfinite(maximumFrameSeconds) && maximumFrameSeconds > 0.0
              ? maximumFrameSeconds
              : DefaultMaximumFrameSeconds)
    , maximumStepsPerFrame_(
          maximumStepsPerFrame > 0
              ? maximumStepsPerFrame
              : DefaultMaximumStepsPerFrame)
{
    // A frame clamp smaller than one simulation step would prevent updates.
    maximumFrameSeconds_ = std::max(maximumFrameSeconds_, fixedStepSeconds_);
}

std::uint32_t SimulationClock::advance(double frameDeltaSeconds) noexcept
{
    if (!std::isfinite(frameDeltaSeconds) || frameDeltaSeconds <= 0.0) {
        return 0;
    }

    accumulator_ += std::min(frameDeltaSeconds, maximumFrameSeconds_);

    std::uint32_t steps = 0;
    while (accumulator_ >= fixedStepSeconds_ && steps < maximumStepsPerFrame_) {
        accumulator_ -= fixedStepSeconds_;
        simulatedSeconds_ += fixedStepSeconds_;
        ++totalSteps_;
        ++steps;
    }

    // Avoid an unbounded catch-up loop after the window has stalled or resumed.
    if (steps == maximumStepsPerFrame_ && accumulator_ >= fixedStepSeconds_) {
        accumulator_ = std::fmod(accumulator_, fixedStepSeconds_);
    }

    return steps;
}

void SimulationClock::reset() noexcept
{
    accumulator_ = 0.0;
    simulatedSeconds_ = 0.0;
    totalSteps_ = 0;
}

double SimulationClock::fixedStepSeconds() const noexcept { return fixedStepSeconds_; }
double SimulationClock::interpolationAlpha() const noexcept { return accumulator_ / fixedStepSeconds_; }
double SimulationClock::simulatedSeconds() const noexcept { return simulatedSeconds_; }
std::uint64_t SimulationClock::totalSteps() const noexcept { return totalSteps_; }

} // namespace orbit::core
