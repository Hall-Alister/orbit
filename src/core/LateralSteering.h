#pragma once

#include "OrbitalSimulation.h"

#include <optional>

namespace orbit::core {

enum class LateralSteeringDirection {
    None,
    Left,
    Right
};

// Converts a lateral steering command into an acceleration perpendicular to
// the satellite's current velocity. Positive Y is up in the simulation frame,
// so Left is a 90-degree counter-clockwise rotation from the direction of
// travel and Right is the opposite.
//
// The caller supplies the acceleration magnitude. This deliberately does not
// define a thruster curve, fuel model, mass model, or input-repeat behaviour.
// Returns no value for invalid state/input or when a non-zero command has no
// well-defined direction of travel.
[[nodiscard]] std::optional<Vector2> calculateLateralSteeringAcceleration(
    const OrbitalState &state,
    LateralSteeringDirection direction,
    double accelerationMagnitudeKmPerSecondSquared
) noexcept;

} // namespace orbit::core
