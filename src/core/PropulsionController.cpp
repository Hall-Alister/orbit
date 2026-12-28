#include "PropulsionController.h"

#include "LateralSteering.h"
#include "ThrustPhysics.h"

#include <cmath>

namespace orbit::core {

bool PropulsionController::applyLateralThrust(
    OrbitalRuntime &runtime,
    PropellantTank &tank,
    LateralSteeringDirection direction,
    double thrustForceNewtons,
    double propellantMassFlowKgPerSecond,
    double totalSatelliteMassKg,
    double frameDurationSeconds
) noexcept
{
    if (runtime.isFaulted() || !tank.isValid()) {
        return false;
    }

    if (direction == LateralSteeringDirection::None) {
        return runtime.setThrustAcceleration({});
    }

    if ((direction != LateralSteeringDirection::Left
         && direction != LateralSteeringDirection::Right)
        || !std::isfinite(propellantMassFlowKgPerSecond)
        || propellantMassFlowKgPerSecond <= 0.0
        || !std::isfinite(frameDurationSeconds)
        || frameDurationSeconds <= 0.0) {
        return false;
    }

    const auto accelerationMagnitude =
        calculateThrustAccelerationMagnitudeKmPerSecondSquared(
            thrustForceNewtons, totalSatelliteMassKg);
    if (!accelerationMagnitude.has_value()
        || *accelerationMagnitude <= 0.0) {
        return false;
    }

    const auto acceleration = calculateLateralSteeringAcceleration(
        runtime.state(), direction, *accelerationMagnitude);
    if (!acceleration.has_value()) {
        return false;
    }

    const double propellantRequiredKg =
        propellantMassFlowKgPerSecond * frameDurationSeconds;
    if (!std::isfinite(propellantRequiredKg) || propellantRequiredKg <= 0.0) {
        return false;
    }

    if (propellantRequiredKg > tank.propellantMassKg()) {
        // Never leave the previous frame's thrust active after the tank can
        // no longer fund the requested burn.
        runtime.setThrustAcceleration({});
        return false;
    }

    // Validate every fallible calculation before mutating the tank. Runtime
    // status was checked above and the acceleration is finite at this point.
    if (!tank.consume(propellantRequiredKg)) {
        return false;
    }

    return runtime.setThrustAcceleration(*acceleration);
}

} // namespace orbit::core
