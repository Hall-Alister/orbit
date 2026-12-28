#include "core/OrbitalRuntime.h"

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

orbit::core::OrbitalState circularOrbit()
{
    using namespace orbit::core;
    constexpr double radiusKm = 7000.0;
    const double speed = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2 / radiusKm);
    return {{radiusKm, 0.0}, {0.0, speed}};
}

void testRuntimeAdvancesOnlyFixedSteps()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(circularOrbit());

    require(runtime.advance(0.001) == 0,
            "frame shorter than one fixed step does not integrate");
    require(runtime.advance(1.0 / 60.0) == 2,
            "one sixtieth of a second produces two 120 Hz steps");
    require(runtime.totalSteps() == 2,
            "runtime counts successfully integrated steps");
    require(std::abs(runtime.simulatedSeconds() - 1.0 / 60.0) < 1e-12,
            "runtime time reflects integrated fixed steps");
}

void testFrameGroupingProducesSameState()
{
    using namespace orbit::core;
    OrbitalRuntime frequentFrames(circularOrbit());
    OrbitalRuntime lessFrequentFrames(circularOrbit());

    for (int frame = 0; frame < 120; ++frame) {
        frequentFrames.advance(1.0 / 120.0);
    }
    for (int frame = 0; frame < 60; ++frame) {
        lessFrequentFrames.advance(1.0 / 60.0);
    }

    const auto &a = frequentFrames.state();
    const auto &b = lessFrequentFrames.state();
    require(std::abs(a.positionKm.x - b.positionKm.x) < 1e-10
                && std::abs(a.positionKm.y - b.positionKm.y) < 1e-10
                && std::abs(a.velocityKmPerSecond.x - b.velocityKmPerSecond.x) < 1e-12
                && std::abs(a.velocityKmPerSecond.y - b.velocityKmPerSecond.y) < 1e-12,
            "equivalent fixed-step time produces equivalent orbital state");
}

void testThrustIsAppliedAcrossSteps()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(circularOrbit());
    require(runtime.setThrustAcceleration({0.0, 0.0001}),
            "finite thrust input is accepted");

    const auto initialVelocity = runtime.state().velocityKmPerSecond;
    require(runtime.advance(1.0 / 120.0) == 1,
            "runtime integrates a thrust-enabled step");
    require(runtime.state().velocityKmPerSecond.y > initialVelocity.y,
            "configured thrust changes velocity in its direction");
}

void testInvalidThrustIsRejectedWithoutChangingInput()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(circularOrbit());
    require(runtime.setThrustAcceleration({0.0, 0.0001}),
            "initial thrust is accepted");
    const auto original = runtime.thrustAcceleration();

    require(!runtime.setThrustAcceleration(
                {std::numeric_limits<double>::infinity(), 0.0}),
            "non-finite thrust is rejected");
    require(runtime.thrustAcceleration().x == original.x
                && runtime.thrustAcceleration().y == original.y,
            "rejected thrust leaves the previous input unchanged");
}

void testFaultStopsRuntimeAndResetRecovers()
{
    using namespace orbit::core;
    OrbitalRuntime runtime({{1e-300, 0.0}, {0.0, 0.0}});

    require(runtime.advance(1.0 / 120.0) == 0,
            "failed integration is not counted as a completed step");
    require(runtime.isFaulted(),
            "failed integration moves runtime into faulted state");
    require(runtime.advance(1.0 / 60.0) == 0,
            "faulted runtime refuses further integration");

    require(runtime.reset(circularOrbit()),
            "valid reset restores runtime");
    require(!runtime.isFaulted() && runtime.totalSteps() == 0
                && runtime.simulatedSeconds() == 0.0,
            "reset clears fault and runtime counters");
    require(runtime.advance(1.0 / 120.0) == 1,
            "runtime advances again after reset");
}

void testInvalidInitialStateIsFaulted()
{
    using namespace orbit::core;
    OrbitalRuntime runtime({{0.0, 0.0}, {0.0, 0.0}});
    require(runtime.isFaulted(),
            "state at Earth's centre is not a usable initial condition");
    require(runtime.advance(1.0) == 0,
            "invalid initial state cannot advance");
}

} // namespace

int main()
{
    testRuntimeAdvancesOnlyFixedSteps();
    testFrameGroupingProducesSameState();
    testThrustIsAppliedAcrossSteps();
    testInvalidThrustIsRejectedWithoutChangingInput();
    testFaultStopsRuntimeAndResetRecovers();
    testInvalidInitialStateIsFaulted();

    std::cout << "All Orbit Janitor orbital runtime tests passed.\n";
    return EXIT_SUCCESS;
}
