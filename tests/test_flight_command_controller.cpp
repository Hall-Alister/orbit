#include "core/FlightCommandController.h"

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

orbit::core::OrbitalState initialState()
{
    return {{7000.0, 0.0}, {0.0, 7.5}};
}

void testNoInputAppliesZeroAcceleration()
{
    using namespace orbit::core;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;

    require(commands.apply(runtime, 0.0002), "neutral command applies");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "neutral command clears thrust acceleration");
}

void testLeftAndRightCommandsReachRuntime()
{
    using namespace orbit::core;
    constexpr double magnitude = 0.0002;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;

    require(commands.setLateralSteering(LateralSteeringDirection::Left),
            "left intent is accepted");
    require(commands.apply(runtime, magnitude), "left intent resolves");
    require(std::abs(runtime.thrustAcceleration().x + magnitude) < 1e-12
                && std::abs(runtime.thrustAcceleration().y) < 1e-12,
            "left acceleration reaches the runtime");

    require(commands.setLateralSteering(LateralSteeringDirection::Right),
            "right intent is accepted");
    require(commands.apply(runtime, magnitude), "right intent resolves");
    require(std::abs(runtime.thrustAcceleration().x - magnitude) < 1e-12
                && std::abs(runtime.thrustAcceleration().y) < 1e-12,
            "right acceleration reaches the runtime");
}

void testCommandChangesSimulationState()
{
    using namespace orbit::core;
    constexpr double magnitude = 0.0002;
    OrbitalRuntime runtime(initialState());
    FlightCommandController commands;

    require(commands.setLateralSteering(LateralSteeringDirection::Left),
            "left intent is accepted");
    require(commands.apply(runtime, magnitude), "left intent applies");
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
    require(commands.apply(runtime, 0.0002), "cleared intent applies");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "cleared intent produces no acceleration");
}

void testInvalidIntentAndMagnitudeAreRejectedWithoutChangingRuntime()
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
    require(!commands.apply(runtime, -0.1), "negative magnitude is rejected");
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
    require(!commands.apply(runtime, 0.0002),
            "nonzero lateral command needs a direction of travel");
}

} // namespace

int main()
{
    testNoInputAppliesZeroAcceleration();
    testLeftAndRightCommandsReachRuntime();
    testCommandChangesSimulationState();
    testClearStopsLateralInput();
    testInvalidIntentAndMagnitudeAreRejectedWithoutChangingRuntime();
    testStationaryStateRejectsNonzeroLateralCommand();

    std::cout << "All Orbit Janitor flight command tests passed.\n";
    return EXIT_SUCCESS;
}
