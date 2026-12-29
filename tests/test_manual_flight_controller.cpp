#include "core/ManualFlightController.h"
#include "core/OrbitalSimulation.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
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

OrbitalState circularState()
{
    const double radiusKm = 7000.0;
    const double speedKmPerSecond = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2 / radiusKm);
    return {{radiusKm, 0.0}, {0.0, speedKmPerSecond}};
}

void testCoastingAdvancesWithoutFuel()
{
    OrbitalRuntime runtime(circularState());
    PropellantTank tank(10.0, 5.0);
    ManualFlightController flight;

    const auto result = flight.advance(
        0.25, 1.0, runtime, tank,
        LateralSteeringDirection::None,
        100.0, 0.02, 100.0);

    require(result.stepsIntegrated == 30, "coasting integrates fixed steps");
    require(!result.thrustApplied, "neutral steering does not apply thrust");
    require(result.propellantUsedKg == 0.0, "coasting consumes no propellant");
    require(tank.propellantMassKg() == 5.0, "tank is unchanged while coasting");
    require(runtime.thrustAcceleration().length() == 0.0,
            "coasting clears runtime acceleration");
    require(runtime.totalSteps() == 30, "runtime records coasting steps");
}

void testManualThrustConsumesFuelAndChangesOrbit()
{
    OrbitalRuntime runtime(circularState());
    PropellantTank tank(10.0, 5.0);
    ManualFlightController flight;

    const OrbitalState initial = runtime.state();
    const auto result = flight.advance(
        0.25, 1.0, runtime, tank,
        LateralSteeringDirection::Left,
        100.0, 0.02, 100.0);

    require(result.stepsIntegrated == 30, "manual burn integrates fixed steps");
    require(result.thrustApplied, "manual burn applies lateral thrust");
    require(std::abs(result.propellantUsedKg - 0.005) < 1e-12,
            "manual burn reports propellant used for simulated steps");
    require(std::abs(tank.propellantMassKg() - 4.995) < 1e-12,
            "manual burn deducts propellant from the tank");
    require(runtime.thrustAcceleration().length() > 0.0,
            "manual burn leaves thrust acceleration for the integrated step");
    require(runtime.state().positionKm.y != initial.positionKm.y
                || runtime.state().velocityKmPerSecond.x
                    != initial.velocityKmPerSecond.x,
            "manual burn changes orbital state continuously");

    const auto coast = flight.advance(
        0.25, 1.0, runtime, tank,
        LateralSteeringDirection::None,
        100.0, 0.02, 100.0);
    require(coast.stepsIntegrated == 30, "release coasts for the next step window");
    require(!coast.thrustApplied, "release does not apply thrust");
    require(coast.propellantUsedKg == 0.0, "release consumes no propellant");
    require(runtime.thrustAcceleration().length() == 0.0,
            "release clears runtime acceleration");
}

void testSimulationTimeScaleAcceleratesManualFlight()
{
    OrbitalRuntime runtime(circularState());
    PropellantTank tank(10.0, 5.0);
    ManualFlightController flight;

    const auto result = flight.advance(
        0.01, 30.0, runtime, tank,
        LateralSteeringDirection::Right,
        100.0, 0.02, 100.0);

    require(result.stepsIntegrated == 36,
            "prototype time scale integrates the scaled fixed steps");
    require(result.thrustApplied, "scaled manual burn applies thrust");
    require(std::abs(result.propellantUsedKg - 0.006) < 1e-12,
            "scaled burn consumes fuel for scaled simulated time");
    require(std::abs(tank.propellantMassKg() - 4.994) < 1e-12,
            "scaled burn updates the tank");
}

void testInsufficientFuelClearsThrustAndCoasts()
{
    OrbitalRuntime runtime(circularState());
    PropellantTank tank(1.0, 0.0001);
    ManualFlightController flight;

    const auto result = flight.advance(
        0.25, 1.0, runtime, tank,
        LateralSteeringDirection::Left,
        100.0, 0.02, 100.0);

    require(result.stepsIntegrated == 30,
            "unfunded burn still advances time as coasting");
    require(!result.thrustApplied, "unfunded burn applies no thrust");
    require(result.propellantUsedKg == 0.0, "unfunded burn consumes no fuel");
    require(result.fuelExhausted && flight.fuelExhausted(),
            "unfunded burn reports fuel exhaustion");
    require(runtime.thrustAcceleration().length() == 0.0,
            "unfunded burn clears thrust acceleration");
    require(std::abs(tank.propellantMassKg() - 0.0001) < 1e-12,
            "unfunded burn leaves remaining fuel unchanged");

    flight.reset();
    require(!flight.fuelExhausted(), "reset clears the exhaustion warning");
}

void testInvalidInputsDoNotMutateState()
{
    OrbitalRuntime runtime(circularState());
    PropellantTank tank(10.0, 5.0);
    ManualFlightController flight;

    const OrbitalState before = runtime.state();
    const auto invalidTime = flight.advance(
        0.25, 0.0, runtime, tank,
        LateralSteeringDirection::Left,
        100.0, 0.02, 100.0);
    require(invalidTime.stepsIntegrated == 0,
            "zero time scale integrates no steps");
    require(tank.propellantMassKg() == 5.0,
            "zero time scale consumes no propellant");
    require(runtime.state().positionKm.x == before.positionKm.x
                && runtime.state().positionKm.y == before.positionKm.y,
            "zero time scale leaves position unchanged");

    const auto invalidForce = flight.advance(
        0.25, 1.0, runtime, tank,
        LateralSteeringDirection::Left,
        0.0, 0.02, 100.0);
    require(invalidForce.stepsIntegrated == 30,
            "invalid force coasts instead of stalling time");
    require(!invalidForce.thrustApplied,
            "invalid force applies no thrust");
    require(tank.propellantMassKg() == 5.0,
            "invalid force consumes no propellant");
}

} // namespace

int main()
{
    testCoastingAdvancesWithoutFuel();
    testManualThrustConsumesFuelAndChangesOrbit();
    testSimulationTimeScaleAcceleratesManualFlight();
    testInsufficientFuelClearsThrustAndCoasts();
    testInvalidInputsDoNotMutateState();

    std::cout << "All Orbit Janitor manual-flight tests passed.\n";
    return EXIT_SUCCESS;
}
