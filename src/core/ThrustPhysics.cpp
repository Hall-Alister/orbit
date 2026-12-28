#include "ThrustPhysics.h"

#include <cmath>

namespace orbit::core {

std::optional<double> calculateThrustAccelerationMagnitudeKmPerSecondSquared(
    double thrustForceNewtons,
    double totalMassKg
) noexcept
{
    if (!std::isfinite(thrustForceNewtons)
        || thrustForceNewtons < 0.0
        || !std::isfinite(totalMassKg)
        || totalMassKg <= 0.0) {
        return std::nullopt;
    }

    const double accelerationKmPerSecondSquared =
        (thrustForceNewtons / totalMassKg) / 1000.0;

    if (!std::isfinite(accelerationKmPerSecondSquared)) {
        return std::nullopt;
    }

    return accelerationKmPerSecondSquared;
}

} // namespace orbit::core
