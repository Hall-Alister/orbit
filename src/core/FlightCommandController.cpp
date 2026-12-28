#include "FlightCommandController.h"

#include "ThrustPhysics.h"

namespace orbit::core {

bool FlightCommandController::setLateralSteering(
    LateralSteeringDirection direction) noexcept
{
    switch (direction) {
    case LateralSteeringDirection::None:
    case LateralSteeringDirection::Left:
    case LateralSteeringDirection::Right:
        lateralSteering_ = direction;
        return true;
    default:
        return false;
    }
}

void FlightCommandController::clearLateralSteering() noexcept
{
    lateralSteering_ = LateralSteeringDirection::None;
}

LateralSteeringDirection FlightCommandController::lateralSteering() const noexcept
{
    return lateralSteering_;
}

bool FlightCommandController::apply(
    OrbitalRuntime &runtime,
    double thrustForceNewtons,
    double totalMassKg) const noexcept
{
    const auto accelerationMagnitude =
        calculateThrustAccelerationMagnitudeKmPerSecondSquared(
            thrustForceNewtons,
            totalMassKg);
    if (!accelerationMagnitude.has_value()) {
        return false;
    }

    const auto acceleration = calculateLateralSteeringAcceleration(
        runtime.state(),
        lateralSteering_,
        *accelerationMagnitude);

    return acceleration.has_value()
        && runtime.setThrustAcceleration(*acceleration);
}

} // namespace orbit::core
