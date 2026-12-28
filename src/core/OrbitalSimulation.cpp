#include "OrbitalSimulation.h"

#include <cmath>

namespace orbit::core {

OrbitalSimulation::OrbitalSimulation(double gravitationalParameterKm3PerSecond2) noexcept
    : gravitationalParameterKm3PerSecond2_(gravitationalParameterKm3PerSecond2)
{
}

bool OrbitalSimulation::isValid() const noexcept
{
    return std::isfinite(gravitationalParameterKm3PerSecond2_)
        && gravitationalParameterKm3PerSecond2_ > 0.0;
}

bool OrbitalSimulation::accelerationAt(
    Vector2 positionKm,
    Vector2 thrustAccelerationKmPerSecondSquared,
    Vector2 &accelerationKmPerSecondSquared
) const noexcept
{
    if (!isValid() || !positionKm.isFinite()
        || !thrustAccelerationKmPerSecondSquared.isFinite()) {
        return false;
    }

    const double radiusKm = std::hypot(positionKm.x, positionKm.y);
    if (!std::isfinite(radiusKm) || radiusKm <= 0.0) {
        return false;
    }

    // a_gravity = -mu * r / |r|^3. Divide in stages to avoid
    // overflowing the radius-cubed intermediate for distant states.
    const double gravityScale =
        -gravitationalParameterKm3PerSecond2_ / radiusKm / radiusKm / radiusKm;
    if (!std::isfinite(gravityScale)) {
        return false;
    }

    const Vector2 gravityAcceleration = positionKm * gravityScale;
    const Vector2 totalAcceleration =
        gravityAcceleration + thrustAccelerationKmPerSecondSquared;
    if (!totalAcceleration.isFinite()) {
        return false;
    }

    accelerationKmPerSecondSquared = totalAcceleration;
    return true;
}

bool OrbitalSimulation::advance(
    OrbitalState &state,
    Vector2 thrustAccelerationKmPerSecondSquared,
    double deltaSeconds
) const noexcept
{
    if (!state.isFinite() || !thrustAccelerationKmPerSecondSquared.isFinite()
        || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) {
        return false;
    }

    Vector2 initialAcceleration;
    if (!accelerationAt(
            state.positionKm,
            thrustAccelerationKmPerSecondSquared,
            initialAcceleration)) {
        return false;
    }

    const Vector2 halfStepVelocity =
        state.velocityKmPerSecond + initialAcceleration * (0.5 * deltaSeconds);
    const Vector2 nextPosition =
        state.positionKm + halfStepVelocity * deltaSeconds;
    if (!halfStepVelocity.isFinite() || !nextPosition.isFinite()) {
        return false;
    }

    Vector2 nextAcceleration;
    if (!accelerationAt(
            nextPosition,
            thrustAccelerationKmPerSecondSquared,
            nextAcceleration)) {
        return false;
    }

    const Vector2 nextVelocity =
        halfStepVelocity + nextAcceleration * (0.5 * deltaSeconds);
    if (!nextVelocity.isFinite()) {
        return false;
    }

    // Commit only after every intermediate value has been validated.
    state.positionKm = nextPosition;
    state.velocityKmPerSecond = nextVelocity;
    return true;
}

} // namespace orbit::core
