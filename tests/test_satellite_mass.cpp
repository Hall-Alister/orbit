#include "core/SatelliteMass.h"
#include "core/PropellantTank.h"
#include "core/ThrustPhysics.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {

void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

orbit::core::ComponentState component(const char *id, double massKg)
{
    return {
        .definitionId = id,
        .family = orbit::core::ComponentFamily::Battery,
        .rarityId = "unclassified",
        .quality = 1.0,
        .condition = 1.0,
        .massKg = massKg
    };
}

void testTotalMassIncludesEachSuppliedMassSource()
{
    using namespace orbit::core;
    SatelliteAssembly assembly;
    require(assembly.install(component("battery-a", 4.0)),
            "component installs");
    require(assembly.install(component("solar-a", 6.0)),
            "second component installs");

    const auto total = calculateTotalSatelliteMassKg(100.0, assembly, 20.0);
    require(total.has_value(), "valid mass inputs produce total mass");
    require(std::abs(*total - 130.0) < 1e-12,
            "total includes non-component dry, installed, and propellant mass");
}

void testZeroOptionalMassSourcesAreValid()
{
    using namespace orbit::core;
    SatelliteAssembly assembly;
    const auto total = calculateTotalSatelliteMassKg(12.0, assembly, 0.0);
    require(total.has_value(), "empty assembly and zero propellant are valid");
    require(std::abs(*total - 12.0) < 1e-12,
            "total mass equals supplied non-component dry mass");
}

void testZeroTotalMassIsRejected()
{
    using namespace orbit::core;
    SatelliteAssembly assembly;
    require(!calculateTotalSatelliteMassKg(0.0, assembly, 0.0),
            "zero total satellite mass is rejected");
}

void testInstalledMassReducesAccelerationForTheSameForce()
{
    using namespace orbit::core;
    SatelliteAssembly lightAssembly;
    SatelliteAssembly heavierAssembly;
    require(heavierAssembly.install(component("extra-battery", 50.0)),
            "additional component installs");

    const auto lightMass = calculateTotalSatelliteMassKg(50.0, lightAssembly, 0.0);
    const auto heavierMass = calculateTotalSatelliteMassKg(50.0, heavierAssembly, 0.0);
    require(lightMass && heavierMass, "both total masses are valid");

    const auto lightAcceleration =
        calculateThrustAccelerationMagnitudeKmPerSecondSquared(100.0, *lightMass);
    const auto heavierAcceleration =
        calculateThrustAccelerationMagnitudeKmPerSecondSquared(100.0, *heavierMass);
    require(lightAcceleration && heavierAcceleration,
            "both thrust acceleration calculations are valid");
    require(std::abs(*lightMass - 50.0) < 1e-12,
            "light satellite mass excludes absent components");
    require(std::abs(*heavierMass - 100.0) < 1e-12,
            "installed component mass contributes to total mass");
    require(std::abs(*heavierAcceleration * 2.0 - *lightAcceleration) < 1e-12,
            "doubling total mass halves acceleration for the same thrust force");
}


void testTankContentsFeedTotalSatelliteMass()
{
    using namespace orbit::core;
    SatelliteAssembly assembly;
    require(assembly.install(component("tank-battery", 3.0)),
            "installed component contributes to tank-backed mass");

    const PropellantTank tank(80.0, 25.0);
    const auto total = calculateTotalSatelliteMassKg(72.0, assembly, tank);
    require(total.has_value(), "valid tank-backed mass is calculated");
    require(std::abs(*total - 100.0) < 1e-12,
            "tank-backed total includes current propellant mass");

    const PropellantTank invalidTank(10.0, 11.0);
    require(!calculateTotalSatelliteMassKg(72.0, assembly, invalidTank),
            "invalid tank state is rejected by mass accounting");
}

void testInvalidAndOverflowingMassInputsAreRejected()
{
    using namespace orbit::core;
    SatelliteAssembly assembly;
    require(!calculateTotalSatelliteMassKg(-1.0, assembly, 0.0),
            "negative non-component mass is rejected");
    require(!calculateTotalSatelliteMassKg(1.0, assembly, -1.0),
            "negative propellant mass is rejected");
    require(!calculateTotalSatelliteMassKg(
                std::numeric_limits<double>::infinity(), assembly, 0.0),
            "infinite non-component mass is rejected");
    require(!calculateTotalSatelliteMassKg(
                std::numeric_limits<double>::max(), assembly,
                std::numeric_limits<double>::max()),
            "overflowing total mass is rejected");
}

} // namespace

int main()
{
    testTotalMassIncludesEachSuppliedMassSource();
    testZeroOptionalMassSourcesAreValid();
    testZeroTotalMassIsRejected();
    testInstalledMassReducesAccelerationForTheSameForce();
    testTankContentsFeedTotalSatelliteMass();
    testInvalidAndOverflowingMassInputsAreRejected();

    std::cout << "All Orbit Janitor satellite mass tests passed.\n";
    return EXIT_SUCCESS;
}
