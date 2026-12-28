#pragma once

#include "SatelliteAssembly.h"

#include <optional>

namespace orbit::core {

// Sums mass that is not represented by installed component instances,
// installed component mass, and carried propellant. The caller supplies the
// first and last values; this function defines no hull, tank, or fuel rules.
[[nodiscard]] std::optional<double> calculateTotalSatelliteMassKg(
    double nonComponentDryMassKg,
    const SatelliteAssembly &assembly,
    double propellantMassKg
) noexcept;

} // namespace orbit::core
