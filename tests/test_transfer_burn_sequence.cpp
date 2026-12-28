#include "core/TransferBurnSequence.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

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

TransferBurn burn(
    std::uint64_t steps,
    LateralSteeringDirection direction = LateralSteeringDirection::Left)
{
    return {steps, direction, 100.0, 0.02, 100.0};
}

void testValidSequenceExecutesContinuousPhysicalSteps()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    TransferBurnSequence sequence;

    require(sequence.start({burn(3), burn(2, LateralSteeringDirection::Right)}),
            "valid caller-authored sequence starts");
    require(sequence.totalSteps() == 5 && sequence.remainingSteps() == 5,
            "sequence exposes its planned step count");

    for (int i = 0; i < 5; ++i) {
        require(sequence.advanceOneStep(runtime, tank),
                "each planned step executes successfully");
    }

    require(sequence.status() == TransferBurnSequence::Status::Completed,
            "sequence completes after its final step");
    require(sequence.elapsedSteps() == 5 && sequence.remainingSteps() == 0,
            "completed sequence reports exact progress");
    require(runtime.totalSteps() == 5,
            "runtime executes five actual fixed simulation steps");
    require(runtime.state().velocityKmPerSecond.x < 0.0,
            "burn sequence changes orbital velocity continuously");
    require(tank.propellantMassKg() < 5.0,
            "each executed step consumes its configured propellant");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "completed sequence clears thrust");
}

void testFuelMassIsRecalculatedAfterEveryStep()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    TransferBurnSequence sequence;
    require(sequence.start({burn(3)}), "single burn starts");

    require(sequence.advanceOneStep(runtime, tank), "first step executes");
    const double firstAcceleration = runtime.thrustAcceleration().length();

    require(sequence.advanceOneStep(runtime, tank), "second step executes");
    const double secondAcceleration = runtime.thrustAcceleration().length();
    require(secondAcceleration > firstAcceleration,
            "lower propellant mass increases acceleration for the same force");
    require(std::abs(tank.propellantMassKg() - (5.0 - 0.02 * runtime.fixedStepSeconds() * 2.0)) < 1e-12,
            "fuel consumption is based on fixed simulation-step duration");
}

void testInvalidPlanDoesNotReplaceRunningSequence()
{
    TransferBurnSequence sequence;
    require(sequence.start({burn(4)}), "initial sequence starts");

    auto invalid = burn(0);
    require(!sequence.start({invalid}), "zero-step segment is rejected");
    require(sequence.status() == TransferBurnSequence::Status::Running
                && sequence.totalSteps() == 4,
            "invalid replacement leaves the existing sequence unchanged");

    invalid = burn(1);
    invalid.nonPropellantSatelliteMassKg =
        std::numeric_limits<double>::infinity();
    require(!sequence.start({invalid}), "non-finite mass is rejected");

    require(!sequence.start({}), "empty sequence is rejected");
}

void testInsufficientFuelAbortsAndClearsThrust()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(1.0, 0.00001);
    TransferBurnSequence sequence;
    require(sequence.start({burn(2)}), "sequence starts before fuel check");

    require(!sequence.advanceOneStep(runtime, tank),
            "unaffordable first step is rejected");
    require(sequence.status() == TransferBurnSequence::Status::Aborted,
            "insufficient fuel aborts the sequence");
    require(sequence.elapsedSteps() == 0 && runtime.totalSteps() == 0,
            "unfunded step does not advance the simulation");
    require(tank.propellantMassKg() == 0.00001,
            "unfunded step does not consume propellant");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "unfunded sequence leaves no active thrust");
}

void testExactStepModeDiscardsPartialRenderFrameTime()
{
    OrbitalRuntime runtime(movingState());
    const double halfStep = runtime.fixedStepSeconds() * 0.5;
    require(runtime.advance(halfStep) == 0,
            "partial render frame does not yet execute a simulation step");

    PropellantTank tank(10.0, 5.0);
    TransferBurnSequence sequence;
    require(sequence.start({burn(1)}), "one-step sequence starts");
    require(sequence.advanceOneStep(runtime, tank),
            "exact-step sequence advances once");
    require(runtime.totalSteps() == 1,
            "exact-step mode executes exactly one simulation step");

    require(runtime.advance(halfStep) == 0,
            "fractional render-frame time is not carried across exact-step mode");
}

void testIntegratorFailureRefundsPropellant()
{
    OrbitalRuntime runtime(
        {{1.79e308, 0.0}, {1.0e308, 0.0}});
    require(!runtime.isFaulted(), "extreme but finite initial state is accepted");

    PropellantTank tank(10.0, 5.0);
    TransferBurnSequence sequence;
    require(sequence.start({burn(1)}), "sequence starts");
    require(!sequence.advanceOneStep(runtime, tank),
            "numerically invalid integration step is rejected");
    require(sequence.status() == TransferBurnSequence::Status::Aborted,
            "failed integration aborts sequence");
    require(tank.propellantMassKg() == 5.0,
            "fuel is refunded when no simulation step is committed");
    require(runtime.totalSteps() == 0,
            "failed integration does not increment completed steps");
}

void testCancellationClearsThrust()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    TransferBurnSequence sequence;
    require(sequence.start({burn(5)}), "sequence starts");
    require(sequence.advanceOneStep(runtime, tank), "first burn step executes");
    require(sequence.cancel(runtime), "active sequence can be cancelled");
    require(sequence.status() == TransferBurnSequence::Status::Aborted,
            "cancelled sequence is marked aborted");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "cancellation clears runtime thrust");
    require(!sequence.advanceOneStep(runtime, tank),
            "aborted sequence cannot continue");
}

} // namespace

int main()
{
    testValidSequenceExecutesContinuousPhysicalSteps();
    testFuelMassIsRecalculatedAfterEveryStep();
    testInvalidPlanDoesNotReplaceRunningSequence();
    testInsufficientFuelAbortsAndClearsThrust();
    testExactStepModeDiscardsPartialRenderFrameTime();
    testIntegratorFailureRefundsPropellant();
    testCancellationClearsThrust();

    std::cout << "All Orbit Janitor transfer burn sequence tests passed.\n";
    return EXIT_SUCCESS;
}
