#include "core/PropulsionController.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {

using namespace orbit::core;

void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

OrbitalState movingState()
{
    return {{7000.0, 0.0}, {0.0, 7.5}};
}

void testSuccessfulThrustConsumesCallerSpecifiedPropellant()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);

    require(PropulsionController::applyLateralThrust(
                runtime, tank, LateralSteeringDirection::Left,
                100.0, 0.02, 100.0, 2.0),
            "valid lateral thrust is applied");
    require(std::abs(tank.propellantMassKg() - 4.96) < 1e-12,
            "fuel use equals caller-supplied mass flow multiplied by duration");
    require(std::abs(runtime.thrustAcceleration().x + 0.001) < 1e-12,
            "physical lateral acceleration reaches the runtime");
}

void testNeutralInputClearsThrustWithoutConsumingFuel()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    require(runtime.setThrustAcceleration({0.0, 0.001}),
            "test precondition sets thrust");

    require(PropulsionController::applyLateralThrust(
                runtime, tank, LateralSteeringDirection::None,
                100.0, 0.02, 100.0, 2.0),
            "neutral input is accepted");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "neutral input clears acceleration");
    require(tank.propellantMassKg() == 5.0,
            "neutral input does not consume propellant");
}

void testInsufficientFuelStopsThrustWithoutConsumingFuel()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 0.01);
    require(runtime.setThrustAcceleration({0.0, 0.0001}),
            "test precondition sets thrust");

    require(!PropulsionController::applyLateralThrust(
                runtime, tank, LateralSteeringDirection::Right,
                100.0, 0.02, 100.0, 1.0),
            "unaffordable thrust is rejected");
    require(tank.propellantMassKg() == 0.01,
            "rejected thrust does not consume fuel");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "insufficient fuel clears thrust to prevent fuel-free acceleration");
}

void testInvalidInputsAreRejectedAtomically()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    require(runtime.setThrustAcceleration({0.0, 0.0001}),
            "test precondition sets thrust");

    require(!PropulsionController::applyLateralThrust(
                runtime, tank, LateralSteeringDirection::Left,
                100.0, 0.0, 100.0, 1.0),
            "zero propellant flow is rejected for active thrust");
    require(!PropulsionController::applyLateralThrust(
                runtime, tank, LateralSteeringDirection::Left,
                100.0, 0.02, 100.0,
                std::numeric_limits<double>::infinity()),
            "non-finite duration is rejected");
    require(!PropulsionController::applyLateralThrust(
                runtime, tank, LateralSteeringDirection::Left,
                100.0, 0.02, 0.0, 1.0),
            "invalid satellite mass is rejected");
    require(tank.propellantMassKg() == 5.0,
            "invalid commands do not consume propellant");
    require(runtime.thrustAcceleration().y == 0.0001,
            "invalid commands do not alter runtime acceleration");
}

void testInvalidDirectionAndFaultedRuntimeAreRejected()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    const auto invalidDirection = static_cast<LateralSteeringDirection>(99);

    require(!PropulsionController::applyLateralThrust(
                runtime, tank, invalidDirection,
                100.0, 0.02, 100.0, 1.0),
            "unknown steering direction is rejected");
    require(tank.propellantMassKg() == 5.0,
            "unknown direction does not consume propellant");

    OrbitalRuntime faulted({{0.0, 0.0}, {0.0, 0.0}});
    require(faulted.isFaulted(), "invalid initial state faults the runtime");
    require(!PropulsionController::applyLateralThrust(
                faulted, tank, LateralSteeringDirection::Left,
                100.0, 0.02, 100.0, 1.0),
            "faulted runtime rejects propulsion");
    require(tank.propellantMassKg() == 5.0,
            "faulted runtime does not consume propellant");
}

void testThrustChangesTheOrbitalState()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    const double frameDuration = runtime.fixedStepSeconds() * 4.0;
    require(PropulsionController::applyLateralThrust(
                runtime, tank, LateralSteeringDirection::Left,
                100.0, 0.02, 100.0, frameDuration),
            "thrust command is applied");
    require(runtime.advance(frameDuration) == 4,
            "runtime advances for the same duration used for fuel accounting");
    require(runtime.state().velocityKmPerSecond.x < 0.0,
            "fuel-backed thrust changes simulated velocity");
}

} // namespace

int main()
{
    testSuccessfulThrustConsumesCallerSpecifiedPropellant();
    testNeutralInputClearsThrustWithoutConsumingFuel();
    testInsufficientFuelStopsThrustWithoutConsumingFuel();
    testInvalidInputsAreRejectedAtomically();
    testInvalidDirectionAndFaultedRuntimeAreRejected();
    testThrustChangesTheOrbitalState();

    std::cout << "All Orbit Janitor propulsion controller tests passed.\n";
    return EXIT_SUCCESS;
}
