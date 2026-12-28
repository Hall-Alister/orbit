#pragma once

#include "OrbitalSimulation.h"

#include <optional>

namespace orbit::core {

// Derived two-body orbital quantities for the supplied instantaneous state.
// Distances are in kilometres; specific energy is km^2/s^2; specific angular
// momentum is km^2/s. Apoapsis and period exist only for bound ellipses.
struct OrbitalElements final {
    double specificOrbitalEnergyKm2PerSecond2 = 0.0;
    double specificAngularMomentumKm2PerSecond = 0.0;
    Vector2 eccentricityVector{};
    double eccentricity = 0.0;
    double periapsisDistanceKm = 0.0;
    std::optional<double> semiMajorAxisKm;
    std::optional<double> apoapsisDistanceKm;
    std::optional<double> orbitalPeriodSeconds;
    bool isBound = false;
};

// Returns no value when the state, gravitational parameter, or derived
// quantities are invalid. Hyperbolic trajectories have a negative
// semi-major axis and no apoapsis or orbital period.
[[nodiscard]] std::optional<OrbitalElements> calculateOrbitalElements(
    const OrbitalState &state,
    double gravitationalParameterKm3PerSecond2 =
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2
) noexcept;

} // namespace orbit::core
