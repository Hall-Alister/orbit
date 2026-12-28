#pragma once

#include "PropellantTank.h"
#include "SatelliteAssembly.h"

#include <optional>

namespace orbit::core {

// Sums caller-supplied non-component dry mass, installed component mass,
// and carried propellant. The scalar overload is useful when mass is sourced
// externally; the tank overload validates and reads the tank's current mass.
[[nodiscard]] std::optional<double> calculateTotalSatelliteMassKg(
    double nonComponentDryMassKg,
    const SatelliteAssembly &assembly,
    double propellantMassKg
) noexcept;

[[nodiscard]] std::optional<double> calculateTotalSatelliteMassKg(
    double nonComponentDryMassKg,
    const SatelliteAssembly &assembly,
    const PropellantTank &tank
) noexcept;

} // namespace orbit::core
