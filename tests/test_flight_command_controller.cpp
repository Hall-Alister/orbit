#include "core/FlightCommandController.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

orbit::core::OrbitalState initialState()
{
    return {{7000.0, 0.0}, {0.0, 7.5}};
}

void testNoInputAppliesZeroAcceleration()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;

    require(commands.apply(runtime, 20.0, 100.0), "neutral command applies");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "neutral command clears thrust acceleration");
}

void testLeftAndRightCommandsUseForceAndMass()
{
    using namespace orbit::core;
    constexpr double forceNewtons = 20.0;
    constexpr double massKg = 100.0;
    constexpr double expectedAcceleration = 0.0002;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;

    require(commands.setLateralSteering(LateralSteeringDirection::Left),
            "left intent is accepted");
    require(commands.apply(runtime, forceNewtons, massKg), "left intent resolves");
    require(std::abs(runtime.thrustAcceleration().x + expectedAcceleration) < 1e-12
                && std::abs(runtime.thrustAcceleration().y) < 1e-12,
            "left acceleration reaches the runtime");

    require(commands.setLateralSteering(LateralSteeringDirection::Right),
            "right intent is accepted");
    require(commands.apply(runtime, forceNewtons, massKg), "right intent resolves");
    require(std::abs(runtime.thrustAcceleration().x - expectedAcceleration) < 1e-12
                && std::abs(runtime.thrustAcceleration().y) < 1e-12,
            "right acceleration reaches the runtime");
}

void testMassChangesAccelerationForSameForce()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;
    require(commands.setLateralSteering(LateralSteeringDirection::Left),
            "left intent is accepted");

    require(commands.apply(runtime, 100.0, 100.0), "first mass applies");
    const double lighterAcceleration = runtime.thrustAcceleration().x;
    require(commands.apply(runtime, 100.0, 200.0), "second mass applies");
    const double heavierAcceleration = runtime.thrustAcceleration().x;

    require(std::abs(lighterAcceleration + 0.001) < 1e-12,
            "100 N on 100 kg produces the expected lateral acceleration");
    require(std::abs(heavierAcceleration + 0.0005) < 1e-12,
            "doubling mass halves acceleration");
}

void testCommandChangesSimulationState()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;

    require(commands.setLateralSteering(LateralSteeringDirection::Left),
            "left intent is accepted");
    require(commands.apply(runtime, 20.0, 100.0), "left intent applies");
    const double step = runtime.fixedStepSeconds();
    require(runtime.advance(step) == 1, "runtime executes one fixed step");
    require(runtime.state().velocityKmPerSecond.x < 0.0,
            "resolved lateral command changes the simulated velocity");
}

void testClearStopsLateralInput()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;
    require(commands.setLateralSteering(LateralSteeringDirection::Left),
            "left intent is accepted");
    commands.clearLateralSteering();
    require(commands.lateralSteering() == LateralSteeringDirection::None,
            "clear resets the current intent");
    require(commands.apply(runtime, 20.0, 100.0), "cleared intent applies");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "cleared intent produces no acceleration");
}

void testInvalidIntentForceAndMassAreRejectedWithoutChangingRuntime()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;
    require(runtime.setThrustAcceleration({0.0, 0.0001}),
            "test precondition sets existing thrust");

    const auto invalidDirection = static_cast<LateralSteeringDirection>(99);
    require(!commands.setLateralSteering(invalidDirection),
            "unknown steering direction is rejected");
    require(commands.lateralSteering() == LateralSteeringDirection::None,
            "invalid direction does not change stored intent");
    require(!commands.apply(runtime, -1.0, 100.0), "negative force is rejected");
    require(!commands.apply(runtime, 10.0, 0.0), "zero mass is rejected");
    require(std::abs(runtime.thrustAcceleration().y - 0.0001) < 1e-12,
            "invalid command leaves previous runtime thrust unchanged");
}

void testStationaryStateRejectsNonzeroLateralCommand()
{
    using namespace orbit::core;
    OrbitalRuntime runtime({{7000.0, 0.0}, {0.0, 0.0}});
    FlightCommandController commands;
    require(commands.setLateralSteering(LateralSteeringDirection::Left),
            "left intent is accepted");
    require(!commands.apply(runtime, 20.0, 100.0),
            "nonzero lateral command needs a direction of travel");
}

} // namespace

int main()
{
    testNoInputAppliesZeroAcceleration();
    testLeftAndRightCommandsUseForceAndMass();
    testMassChangesAccelerationForSameForce();
    testCommandChangesSimulationState();
    testClearStopsLateralInput();
    testInvalidIntentForceAndMassAreRejectedWithoutChangingRuntime();
    testStationaryStateRejectsNonzeroLateralCommand();

    std::cout << "All Orbit Janitor flight command tests passed.\n";
    return EXIT_SUCCESS;
}
