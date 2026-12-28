#include "LateralSteering.h"

#include <cmath>

namespace orbit::core {

std::optional<Vector2> calculateLateralSteeringAcceleration(
    const OrbitalState &state,
    LateralSteeringDirection direction,
    double accelerationMagnitudeKmPerSecondSquared
) noexcept
{
    if (!state.isFinite()
        || !std::isfinite(accelerationMagnitudeKmPerSecondSquared)
        || accelerationMagnitudeKmPerSecondSquared < 0.0) {
        return std::nullopt;
    }

    if (direction == LateralSteeringDirection::None
        || accelerationMagnitudeKmPerSecondSquared == 0.0) {
        return Vector2{};
    }

    if (direction != LateralSteeringDirection::Left
        && direction != LateralSteeringDirection::Right) {
        return std::nullopt;
    }

    const double speed = std::hypot(
        state.velocityKmPerSecond.x,
        state.velocityKmPerSecond.y);
    if (!std::isfinite(speed) || speed <= 0.0) {
        return std::nullopt;
    }

    // Rotate the unit velocity vector 90 degrees counter-clockwise.
    Vector2 leftNormal{
        -state.velocityKmPerSecond.y / speed,
        state.velocityKmPerSecond.x / speed
    };

    if (direction == LateralSteeringDirection::Right) {
        leftNormal = leftNormal * -1.0;
    }

    const Vector2 acceleration =
        leftNormal * accelerationMagnitudeKmPerSecondSquared;
    if (!acceleration.isFinite()) {
        return std::nullopt;
    }

    return acceleration;
}

} // namespace orbit::core
