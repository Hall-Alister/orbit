#include "core/OrbitalSimulation.h"

#include <algorithm>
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

double specificOrbitalEnergy(const orbit::core::OrbitalState &state)
{
    using orbit::core::OrbitalSimulation;
    const double speedSquared = state.velocityKmPerSecond.lengthSquared();
    const double radius = state.positionKm.length();
    return 0.5 * speedSquared
        - OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2 / radius;
}

double specificAngularMomentum(const orbit::core::OrbitalState &state)
{
    return state.positionKm.x * state.velocityKmPerSecond.y
        - state.positionKm.y * state.velocityKmPerSecond.x;
}

void testGravityAcceleratesTowardEarth()
{
    using namespace orbit::core;
    OrbitalSimulation simulation;
    OrbitalState state{{7000.0, 0.0}, {0.0, 0.0}};

    require(simulation.advance(state, {}, 0.001), "valid gravity step advances");
    require(state.velocityKmPerSecond.x < 0.0,
            "gravity accelerates toward Earth's centre");
    require(std::abs(state.velocityKmPerSecond.y) < 1e-15,
            "gravity does not invent lateral acceleration");
}

void testCircularOrbitRemainsBounded()
{
    using namespace orbit::core;
    OrbitalSimulation simulation;
    constexpr double radiusKm = 7000.0;
    const double circularSpeed = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2 / radiusKm);
    OrbitalState state{{radiusKm, 0.0}, {0.0, circularSpeed}};

    const double initialEnergy = specificOrbitalEnergy(state);
    double minimumRadius = radiusKm;
    double maximumRadius = radiusKm;

    for (int step = 0; step < 6000; ++step) {
        require(simulation.advance(state, {}, 1.0),
                "circular-orbit integration step succeeds");
        const double currentRadius = state.positionKm.length();
        minimumRadius = std::min(minimumRadius, currentRadius);
        maximumRadius = std::max(maximumRadius, currentRadius);
    }

    require(maximumRadius - minimumRadius < 0.01,
            "velocity-Verlet keeps circular-orbit radius bounded");
    require(std::abs(specificOrbitalEnergy(state) - initialEnergy) < 1e-8,
            "specific orbital energy remains stable");
}

void testEllipticalOrbitCompletesAFullRevolution()
{
    using namespace orbit::core;
    constexpr double periapsisKm = 7000.0;
    constexpr double eccentricity = 0.2;
    constexpr double stepSeconds = 1.0 / 120.0;
    constexpr double expectedApoapsisKm =
        periapsisKm * (1.0 + eccentricity) / (1.0 - eccentricity);

    OrbitalSimulation simulation;
    const double mu = OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2;
    const double semiMajorAxisKm = periapsisKm / (1.0 - eccentricity);
    const double periapsisSpeed = std::sqrt(
        mu * (1.0 + eccentricity) / periapsisKm);
    const double periodSeconds = 2.0 * std::acos(-1.0)
        * std::sqrt(semiMajorAxisKm * semiMajorAxisKm * semiMajorAxisKm / mu);
    const int steps = static_cast<int>(std::llround(periodSeconds / stepSeconds));

    OrbitalState state{{periapsisKm, 0.0}, {0.0, periapsisSpeed}};
    const double initialEnergy = specificOrbitalEnergy(state);
    const double initialAngularMomentum = specificAngularMomentum(state);
    double minimumRadiusKm = periapsisKm;
    double maximumRadiusKm = periapsisKm;

    for (int step = 0; step < steps; ++step) {
        require(simulation.advance(state, {}, stepSeconds),
                "elliptical-orbit integration step succeeds");
        const double radiusKm = state.positionKm.length();
        minimumRadiusKm = std::min(minimumRadiusKm, radiusKm);
        maximumRadiusKm = std::max(maximumRadiusKm, radiusKm);
    }

    const double finalEnergy = specificOrbitalEnergy(state);
    const double finalAngularMomentum = specificAngularMomentum(state);
    const double finalPositionErrorKm = std::hypot(
        state.positionKm.x - periapsisKm, state.positionKm.y);
    const double relativeEnergyDrift =
        std::abs(finalEnergy - initialEnergy) / std::abs(initialEnergy);
    const double relativeAngularMomentumDrift =
        std::abs(finalAngularMomentum - initialAngularMomentum)
        / std::abs(initialAngularMomentum);

    require(std::abs(minimumRadiusKm - periapsisKm) < 0.01,
            "elliptical orbit reaches the expected periapsis");
    require(std::abs(maximumRadiusKm - expectedApoapsisKm) < 0.1,
            "elliptical orbit reaches the expected apoapsis");
    require(relativeEnergyDrift < 1e-10,
            "specific orbital energy remains stable over a full ellipse");
    require(relativeAngularMomentumDrift < 1e-10,
            "specific angular momentum remains stable over a full ellipse");
    require(finalPositionErrorKm < 0.1,
            "elliptical orbit returns close to its starting position");
}

void testThrustChangesVelocity()
{
    using namespace orbit::core;
    OrbitalSimulation simulation;
    OrbitalState state{{7000.0, 0.0}, {0.0, 0.0}};

    require(simulation.advance(state, {0.001, 0.0}, 1.0),
            "thrust step succeeds");
    require(state.velocityKmPerSecond.x > -0.01,
            "outward thrust offsets part of inward gravity");
    require(state.velocityKmPerSecond.x < 0.0,
            "gravity remains active while thrust is applied");
}

void testInvalidInputLeavesStateUnchanged()
{
    using namespace orbit::core;
    OrbitalSimulation simulation;
    OrbitalState state{{7000.0, 0.0}, {0.0, 7.5}};
    const OrbitalState original = state;

    require(!simulation.advance(state, {}, 0.0),
            "zero duration is rejected");
    require(state.positionKm.x == original.positionKm.x
                && state.positionKm.y == original.positionKm.y
                && state.velocityKmPerSecond.x == original.velocityKmPerSecond.x
                && state.velocityKmPerSecond.y == original.velocityKmPerSecond.y,
            "rejected step leaves state unchanged");

    require(!simulation.advance(state, {std::nan(""), 0.0}, 1.0),
            "non-finite thrust is rejected");
    require(!simulation.advance(state, {}, std::numeric_limits<double>::infinity()),
            "non-finite duration is rejected");
}

void testSingularityAndInvalidGravityAreRejected()
{
    using namespace orbit::core;
    OrbitalSimulation simulation;
    OrbitalState atEarthCentre{{0.0, 0.0}, {0.0, 0.0}};
    require(!simulation.advance(atEarthCentre, {}, 1.0),
            "gravity singularity at Earth's centre is rejected");

    OrbitalSimulation invalidSimulation(-1.0);
    OrbitalState validState{{7000.0, 0.0}, {0.0, 7.5}};
    require(!invalidSimulation.advance(validState, {}, 1.0),
            "invalid gravitational parameter is rejected");
}

} // namespace

int main()
{
    testGravityAcceleratesTowardEarth();
    testCircularOrbitRemainsBounded();
    testEllipticalOrbitCompletesAFullRevolution();
    testThrustChangesVelocity();
    testInvalidInputLeavesStateUnchanged();
    testSingularityAndInvalidGravityAreRejected();

    std::cout << "All Orbit Janitor orbital simulation tests passed.\n";
    return EXIT_SUCCESS;
}
