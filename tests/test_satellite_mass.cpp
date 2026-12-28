#include "core/SatelliteMass.h"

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
    testInvalidAndOverflowingMassInputsAreRejected();

    std::cout << "All Orbit Janitor satellite mass tests passed.\n";
    return EXIT_SUCCESS;
}
