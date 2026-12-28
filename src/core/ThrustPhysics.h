#pragma once

#include <optional>

namespace orbit::core {

// Converts a caller-supplied thrust force and total satellite mass into
// acceleration in the orbital core's km/s^2 units. Newtons / kilograms gives
// m/s^2, so the result is divided by 1000. No thruster curve or fuel model is
// defined here.
[[nodiscard]] std::optional<double> calculateThrustAccelerationMagnitudeKmPerSecondSquared(
    double thrustForceNewtons,
    double totalMassKg
) noexcept;

} // namespace orbit::core
