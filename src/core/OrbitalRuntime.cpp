#include "OrbitalRuntime.h"

#include <cmath>

namespace orbit::core {

OrbitalRuntime::OrbitalRuntime(
    OrbitalState initialState,
    SimulationClock clock,
    OrbitalSimulation simulation
) noexcept
    : clock_(clock)
    , simulation_(simulation)
    , state_(initialState)
{
    if (!simulation_.isValid() || !isUsableState(state_)) {
        status_ = Status::Faulted;
    }
}

std::uint32_t OrbitalRuntime::advance(double frameDeltaSeconds) noexcept
{
    if (status_ == Status::Faulted) {
        return 0;
    }

    return integrateFixedSteps(clock_.advance(frameDeltaSeconds));
}

std::uint32_t OrbitalRuntime::advanceFixedSteps(std::uint32_t steps) noexcept
{
    // Exact-step mode is independent of any fractional render-frame backlog.
    clock_.reset();
    const std::uint32_t completed = integrateFixedSteps(steps);
    clock_.reset();
    return completed;
}

std::uint32_t OrbitalRuntime::integrateFixedSteps(std::uint32_t steps) noexcept
{
    if (status_ == Status::Faulted) {
        return 0;
    }

    std::uint32_t completedSteps = 0;
    const double stepSeconds = clock_.fixedStepSeconds();

    for (std::uint32_t step = 0; step < steps; ++step) {
        if (!simulation_.advance(state_, thrustAcceleration_, stepSeconds)) {
            // Preserve the last valid physical state and stop rather than
            // allowing invalid coordinates to propagate through later frames.
            status_ = Status::Faulted;
            break;
        }

        simulatedSeconds_ += stepSeconds;
        ++totalSteps_;
        ++completedSteps;
    }

    return completedSteps;
}

bool OrbitalRuntime::setThrustAcceleration(
    Vector2 accelerationKmPerSecondSquared
) noexcept
{
    if (!accelerationKmPerSecondSquared.isFinite()
        || status_ == Status::Faulted) {
        return false;
    }

    thrustAcceleration_ = accelerationKmPerSecondSquared;
    return true;
}

bool OrbitalRuntime::reset(const OrbitalState &initialState) noexcept
{
    if (!simulation_.isValid() || !isUsableState(initialState)) {
        return false;
    }

    state_ = initialState;
    thrustAcceleration_ = {};
    clock_.reset();
    status_ = Status::Ready;
    simulatedSeconds_ = 0.0;
    totalSteps_ = 0;
    return true;
}

const OrbitalState &OrbitalRuntime::state() const noexcept { return state_; }

Vector2 OrbitalRuntime::thrustAcceleration() const noexcept
{
    return thrustAcceleration_;
}

OrbitalRuntime::Status OrbitalRuntime::status() const noexcept { return status_; }

bool OrbitalRuntime::isFaulted() const noexcept
{
    return status_ == Status::Faulted;
}

double OrbitalRuntime::fixedStepSeconds() const noexcept
{
    return clock_.fixedStepSeconds();
}

double OrbitalRuntime::simulatedSeconds() const noexcept
{
    return simulatedSeconds_;
}

std::uint64_t OrbitalRuntime::totalSteps() const noexcept { return totalSteps_; }

bool OrbitalRuntime::isUsableState(const OrbitalState &state) noexcept
{
    if (!state.isFinite()) {
        return false;
    }

    const double radiusKm = std::hypot(state.positionKm.x, state.positionKm.y);
    return std::isfinite(radiusKm) && radiusKm > 0.0;
}

} // namespace orbit::core
