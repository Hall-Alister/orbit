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

void testNewtonSecondLawAndUnitConversion()
{
    using orbit::core::calculateThrustAccelerationMagnitudeKmPerSecondSquared;
    const auto acceleration = calculateThrustAccelerationMagnitudeKmPerSecondSquared(
        100.0, 100.0);
    require(acceleration.has_value(), "valid force and mass produce acceleration");
    require(std::abs(*acceleration - 0.001) < 1e-12,
            "100 N on 100 kg converts to 0.001 km/s^2");

    const auto heavier = calculateThrustAccelerationMagnitudeKmPerSecondSquared(
        100.0, 200.0);
    require(heavier.has_value(), "heavier mass remains valid");
    require(std::abs(*heavier - 0.0005) < 1e-12,
            "doubling mass halves acceleration for the same force");
}

void testZeroForceProducesZeroAcceleration()
{
    using orbit::core::calculateThrustAccelerationMagnitudeKmPerSecondSquared;
    const auto acceleration = calculateThrustAccelerationMagnitudeKmPerSecondSquared(
        0.0, 100.0);
    require(acceleration.has_value(), "zero force is valid");
    require(*acceleration == 0.0, "zero force produces zero acceleration");
}

void testInvalidAndOverflowingInputsAreRejected()
{
    using orbit::core::calculateThrustAccelerationMagnitudeKmPerSecondSquared;
    require(!calculateThrustAccelerationMagnitudeKmPerSecondSquared(-1.0, 100.0),
            "negative force is rejected");
    require(!calculateThrustAccelerationMagnitudeKmPerSecondSquared(10.0, 0.0),
            "zero mass is rejected");
    require(!calculateThrustAccelerationMagnitudeKmPerSecondSquared(10.0, -1.0),
            "negative mass is rejected");
    require(!calculateThrustAccelerationMagnitudeKmPerSecondSquared(
                std::numeric_limits<double>::infinity(), 100.0),
            "infinite force is rejected");
    require(!calculateThrustAccelerationMagnitudeKmPerSecondSquared(
                10.0, std::numeric_limits<double>::quiet_NaN()),
            "NaN mass is rejected");
    require(!calculateThrustAccelerationMagnitudeKmPerSecondSquared(
                1e308, 1e-308),
            "overflowing acceleration is rejected");
}

} // namespace

int main()
{
    testNewtonSecondLawAndUnitConversion();
    testZeroForceProducesZeroAcceleration();
    testInvalidAndOverflowingInputsAreRejected();

    std::cout << "All Orbit Janitor thrust physics tests passed.\n";
    return EXIT_SUCCESS;
}
