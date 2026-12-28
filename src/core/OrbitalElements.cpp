#include "OrbitalElements.h"

#include <cmath>
#include <numbers>

namespace orbit::core {

std::optional<OrbitalElements> calculateOrbitalElements(
    const OrbitalState &state,
    double gravitationalParameterKm3PerSecond2
) noexcept
{
    if (!state.isFinite()
        || !std::isfinite(gravitationalParameterKm3PerSecond2)
        || gravitationalParameterKm3PerSecond2 <= 0.0) {
        return std::nullopt;
    }

    const double radiusKm = std::hypot(state.positionKm.x, state.positionKm.y);
    if (!std::isfinite(radiusKm) || radiusKm <= 0.0) {
        return std::nullopt;
    }

    const double speedSquared = state.velocityKmPerSecond.lengthSquared();
    const double radialProduct =
        state.positionKm.x * state.velocityKmPerSecond.x
        + state.positionKm.y * state.velocityKmPerSecond.y;
    const double angularMomentum =
        state.positionKm.x * state.velocityKmPerSecond.y
        - state.positionKm.y * state.velocityKmPerSecond.x;

    const double gravitationalPotential = gravitationalParameterKm3PerSecond2 / radiusKm;
    const double energy = 0.5 * speedSquared - gravitationalPotential;
    if (!std::isfinite(speedSquared) || !std::isfinite(radialProduct)
        || !std::isfinite(angularMomentum) || !std::isfinite(energy)) {
        return std::nullopt;
    }

    const Vector2 eccentricityVector = (
        state.positionKm * (speedSquared - gravitationalPotential)
        - state.velocityKmPerSecond * radialProduct
    ) / gravitationalParameterKm3PerSecond2;
    const double eccentricity = eccentricityVector.length();
    const double semiLatusRectumKm =
        angularMomentum * angularMomentum / gravitationalParameterKm3PerSecond2;

    if (!eccentricityVector.isFinite() || !std::isfinite(eccentricity)
        || !std::isfinite(semiLatusRectumKm)) {
        return std::nullopt;
    }

    const double periapsisDistanceKm = semiLatusRectumKm / (1.0 + eccentricity);
    if (!std::isfinite(periapsisDistanceKm)) {
        return std::nullopt;
    }

    OrbitalElements elements;
    elements.specificOrbitalEnergyKm2PerSecond2 = energy;
    elements.specificAngularMomentumKm2PerSecond = angularMomentum;
    elements.eccentricityVector = eccentricityVector;
    elements.eccentricity = eccentricity;
    elements.periapsisDistanceKm = periapsisDistanceKm;

    if (energy != 0.0) {
        const double semiMajorAxisKm =
            -gravitationalParameterKm3PerSecond2 / (2.0 * energy);
        if (std::isfinite(semiMajorAxisKm)) {
            elements.semiMajorAxisKm = semiMajorAxisKm;
        }
    }

    elements.isBound = energy < 0.0 && eccentricity < 1.0;
    if (elements.isBound) {
        const double denominator = 1.0 - eccentricity;
        if (denominator <= 0.0) {
            return std::nullopt;
        }

        const double apoapsisDistanceKm = semiLatusRectumKm / denominator;
        if (!std::isfinite(apoapsisDistanceKm)) {
            return std::nullopt;
        }
        elements.apoapsisDistanceKm = apoapsisDistanceKm;

        if (elements.semiMajorAxisKm && *elements.semiMajorAxisKm > 0.0) {
            const double semiMajorAxisKm = *elements.semiMajorAxisKm;
            const double periodSeconds = 2.0 * std::numbers::pi
                * semiMajorAxisKm
                * std::sqrt(semiMajorAxisKm / gravitationalParameterKm3PerSecond2);
            if (std::isfinite(periodSeconds)) {
                elements.orbitalPeriodSeconds = periodSeconds;
            }
        }
    }

    return elements;
}

} // namespace orbit::core
