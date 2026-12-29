#include "ManualFlightController.h"

#include "PropulsionController.h"

#include <algorithm>
#include <cmath>

namespace orbit::core {

ManualFlightController::ManualFlightController(
    double fixedStepSeconds,
    std::uint32_t maximumStepsPerUpdate
) noexcept
    : fixedStepSeconds_(
          std::isfinite(fixedStepSeconds) && fixedStepSeconds > 0.0
              ? fixedStepSeconds
              : SimulationClock::DefaultFixedStepSeconds)
    , maximumStepsPerUpdate_(
          maximumStepsPerUpdate > 0
              ? maximumStepsPerUpdate
              : DefaultMaximumStepsPerUpdate)
{
}

ManualFlightResult ManualFlightController::advance(
    double wallDeltaSeconds,
    double simulationTimeScale,
    OrbitalRuntime &runtime,
    PropellantTank &tank,
    LateralSteeringDirection steering,
    double thrustForceNewtons,
    double propellantMassFlowKgPerSecond,
    double nonPropellantSatelliteMassKg
) noexcept
{
    ManualFlightResult result;
    result.fuelExhausted = fuelExhausted_;

    if (runtime.isFaulted() || !tank.isValid()
        || !std::isfinite(wallDeltaSeconds) || wallDeltaSeconds <= 0.0
        || !std::isfinite(simulationTimeScale) || simulationTimeScale <= 0.0) {
        return result;
    }

    const double scaledDeltaSeconds =
        std::min(wallDeltaSeconds, MaximumWallFrameSeconds) * simulationTimeScale;
    if (!std::isfinite(scaledDeltaSeconds) || scaledDeltaSeconds <= 0.0) {
        return result;
    }

    accumulatorSeconds_ += scaledDeltaSeconds;
    std::uint32_t steps = 0;
    while (accumulatorSeconds_ + 1e-12 >= fixedStepSeconds_
           && steps < maximumStepsPerUpdate_) {
        accumulatorSeconds_ -= fixedStepSeconds_;
        if (accumulatorSeconds_ < 0.0 && accumulatorSeconds_ > -1e-12) {
            accumulatorSeconds_ = 0.0;
        }
        ++steps;
    }
    if (steps == maximumStepsPerUpdate_
        && accumulatorSeconds_ >= fixedStepSeconds_) {
        accumulatorSeconds_ = std::fmod(accumulatorSeconds_, fixedStepSeconds_);
    }

    if (steps == 0) {
        if (steering == LateralSteeringDirection::None) {
            (void)runtime.setThrustAcceleration({});
        }
        result.fuelExhausted = fuelExhausted_;
        return result;
    }

    if (steering == LateralSteeringDirection::None) {
        (void)runtime.setThrustAcceleration({});
        result.stepsIntegrated = runtime.advanceFixedSteps(steps);
        result.fuelExhausted = fuelExhausted_;
        return result;
    }

    const double requiredPropellantKg =
        propellantMassFlowKgPerSecond * fixedStepSeconds_;
    const bool validBurnInputs =
        (steering == LateralSteeringDirection::Left
         || steering == LateralSteeringDirection::Right)
        && std::isfinite(thrustForceNewtons) && thrustForceNewtons > 0.0
        && std::isfinite(propellantMassFlowKgPerSecond)
        && propellantMassFlowKgPerSecond > 0.0
        && std::isfinite(nonPropellantSatelliteMassKg)
        && nonPropellantSatelliteMassKg > 0.0
        && std::isfinite(requiredPropellantKg)
        && requiredPropellantKg > 0.0;

    std::uint32_t remainingSteps = steps;
    bool burning = validBurnInputs;
    if (!burning) {
        (void)runtime.setThrustAcceleration({});
    }

    while (remainingSteps > 0) {
        if (!burning) {
            (void)runtime.setThrustAcceleration({});
            const auto completed = runtime.advanceFixedSteps(remainingSteps);
            result.stepsIntegrated += completed;
            break;
        }

        if (requiredPropellantKg > tank.propellantMassKg()) {
            fuelExhausted_ = true;
            burning = false;
            continue;
        }

        const double totalMassKg =
            nonPropellantSatelliteMassKg + tank.propellantMassKg();
        if (!PropulsionController::applyLateralThrust(
                runtime,
                tank,
                steering,
                thrustForceNewtons,
                propellantMassFlowKgPerSecond,
                totalMassKg,
                fixedStepSeconds_)) {
            if (requiredPropellantKg > tank.propellantMassKg()) {
                fuelExhausted_ = true;
            }
            (void)runtime.setThrustAcceleration({});
            burning = false;
            continue;
        }

        if (runtime.advanceFixedSteps(1) != 1) {
            (void)tank.refill(requiredPropellantKg);
            (void)runtime.setThrustAcceleration({});
            break;
        }

        result.propellantUsedKg += requiredPropellantKg;
        result.thrustApplied = true;
        ++result.stepsIntegrated;
        --remainingSteps;
    }

    result.fuelExhausted = fuelExhausted_;
    return result;
}

void ManualFlightController::reset() noexcept
{
    accumulatorSeconds_ = 0.0;
    fuelExhausted_ = false;
}

double ManualFlightController::fixedStepSeconds() const noexcept
{
    return fixedStepSeconds_;
}

bool ManualFlightController::fuelExhausted() const noexcept
{
    return fuelExhausted_;
}

} // namespace orbit::core
