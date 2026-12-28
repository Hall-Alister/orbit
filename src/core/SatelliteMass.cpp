#include "SatelliteMass.h"

#include <cmath>

namespace orbit::core {

std::optional<double> calculateTotalSatelliteMassKg(
    double nonComponentDryMassKg,
    const SatelliteAssembly &assembly,
    double propellantMassKg) noexcept
{
    const double installedMassKg = assembly.installedMassKg();
    if (!std::isfinite(nonComponentDryMassKg)
        || nonComponentDryMassKg < 0.0
        || !std::isfinite(installedMassKg)
        || installedMassKg < 0.0
        || !std::isfinite(propellantMassKg)
        || propellantMassKg < 0.0) {
        return std::nullopt;
    }

    const double totalMassKg =
        nonComponentDryMassKg + installedMassKg + propellantMassKg;
    if (!std::isfinite(totalMassKg) || totalMassKg <= 0.0) {
        return std::nullopt;
    }

    return totalMassKg;
}

std::optional<double> calculateTotalSatelliteMassKg(
    double nonComponentDryMassKg,
    const SatelliteAssembly &assembly,
    const PropellantTank &tank) noexcept
{
    if (!tank.isValid()) {
        return std::nullopt;
    }

    return calculateTotalSatelliteMassKg(
        nonComponentDryMassKg,
        assembly,
        tank.propellantMassKg());
}

} // namespace orbit::core
