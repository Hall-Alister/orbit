#include "core/OrbitalElements.h"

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

void testCircularOrbitElements()
{
    using namespace orbit::core;
    constexpr double radiusKm = 7000.0;
    const double mu = OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2;
    const double circularSpeed = std::sqrt(mu / radiusKm);
    const OrbitalState state{{radiusKm, 0.0}, {0.0, circularSpeed}};

    const auto elements = calculateOrbitalElements(state);
    require(elements.has_value(), "circular orbit produces elements");
    require(elements->isBound, "circular orbit is bound");
    require(elements->eccentricity < 1e-10, "circular orbit eccentricity is near zero");
    require(elements->semiMajorAxisKm.has_value(), "ellipse has semi-major axis");
    require(elements->apoapsisDistanceKm.has_value(), "ellipse has apoapsis");
    require(elements->orbitalPeriodSeconds.has_value(), "ellipse has period");
    require(std::abs(*elements->semiMajorAxisKm - radiusKm) < 1e-8,
            "circular semi-major axis matches radius");
    require(std::abs(elements->periapsisDistanceKm - radiusKm) < 1e-8,
            "circular periapsis matches radius");
    require(std::abs(*elements->apoapsisDistanceKm - radiusKm) < 1e-8,
            "circular apoapsis matches radius");
}

void testEllipticalOrbitElements()
{
    using namespace orbit::core;
    const OrbitalState state{{7000.0, 0.0}, {0.0, 8.0}};
    const auto elements = calculateOrbitalElements(state);

    require(elements.has_value(), "elliptical state produces elements");
    require(elements->isBound, "elliptical state is bound");
    require(elements->eccentricity > 0.0 && elements->eccentricity < 1.0,
            "elliptical eccentricity is between zero and one");
    require(elements->periapsisDistanceKm < *elements->apoapsisDistanceKm,
            "ellipse apoapsis exceeds periapsis");
    require(elements->orbitalPeriodSeconds.has_value(),
            "ellipse has an orbital period");
}

void testHyperbolicOrbitElements()
{
    using namespace orbit::core;
    const OrbitalState state{{7000.0, 0.0}, {0.0, 12.0}};
    const auto elements = calculateOrbitalElements(state);

    require(elements.has_value(), "hyperbolic state produces elements");
    require(!elements->isBound, "hyperbolic state is not bound");
    require(elements->eccentricity > 1.0, "hyperbolic eccentricity exceeds one");
    require(elements->semiMajorAxisKm.has_value()
                && *elements->semiMajorAxisKm < 0.0,
            "hyperbolic semi-major axis is negative");
    require(!elements->apoapsisDistanceKm.has_value(),
            "hyperbolic trajectory has no apoapsis");
    require(!elements->orbitalPeriodSeconds.has_value(),
            "hyperbolic trajectory has no orbital period");
}

void testInvalidStatesAreRejected()
{
    using namespace orbit::core;
    require(!calculateOrbitalElements({{0.0, 0.0}, {0.0, 0.0}}).has_value(),
            "Earth-centre singularity is rejected");
    require(!calculateOrbitalElements(
                {{7000.0, 0.0}, {0.0, 7.5}},
                std::numeric_limits<double>::infinity()).has_value(),
            "non-finite gravitational parameter is rejected");
    require(!calculateOrbitalElements(
                {{7000.0, 0.0}, {std::nan(""), 7.5}}).has_value(),
            "non-finite velocity is rejected");
}

} // namespace

int main()
{
    testCircularOrbitElements();
    testEllipticalOrbitElements();
    testHyperbolicOrbitElements();
    testInvalidStatesAreRejected();

    std::cout << "All Orbit Janitor orbital-elements tests passed.\n";
    return EXIT_SUCCESS;
}
