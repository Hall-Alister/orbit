#include "core/PacedTransferExecution.h"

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

TransferBurn burn(std::uint64_t steps)
{
    return {steps, LateralSteeringDirection::Left, 100.0, 0.02, 100.0};
}

TransferPacingSettings tenSecondPacing()
{
    TransferPacingSettings settings;
    settings.minimumRealSeconds = 10.0;
    settings.maximumRealSeconds = 10.0;
    settings.referenceTransferSeconds = 1.0;
    return settings;
}

void testPacingAdvancesExactFixedSteps()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    PacedTransferExecution transfer;

    require(transfer.start({burn(240)}, runtime, tank, tenSecondPacing()),
            "valid caller-authored transfer starts");
    require(std::abs(transfer.realDurationSeconds() - 10.0) < 1e-12,
            "transfer uses configured wall-clock duration");
    require(std::abs(transfer.simulationSecondsPerRealSecond() - 0.2) < 1e-12,
            "transfer calculates simulation acceleration rate");

    require(transfer.advance(2.5, runtime, tank) == 60,
            "first wall-clock interval advances sixty fixed steps");
    require(transfer.elapsedSteps() == 60 && transfer.progress() == 0.25,
            "transfer exposes accurate intermediate progress");
    require(runtime.totalSteps() == 60,
            "paced steps are real orbital integration steps");

    require(transfer.advance(7.5, runtime, tank) == 180,
            "remaining wall-clock interval executes remaining steps");
    require(transfer.status() == PacedTransferExecution::Status::Completed,
            "transfer completes at the end of its authored sequence");
    require(transfer.progress() == 1.0 && transfer.elapsedSteps() == 240,
            "completed transfer reports full progress");
    require(runtime.totalSteps() == 240,
            "runtime has integrated every planned fixed step");
}

void testFractionalStepCreditIsRetained()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    PacedTransferExecution transfer;
    require(transfer.start({burn(2)}, runtime, tank, tenSecondPacing()),
            "short transfer starts");

    require(transfer.advance(2.0, runtime, tank) == 0,
            "sub-step wall-clock interval does not integrate early");
    require(transfer.advance(3.0, runtime, tank) == 1,
            "fractional step credit is retained for the next update");
    require(transfer.elapsedSteps() == 1,
            "one complete simulation step has elapsed");
}

void testInvalidDeltaDoesNotAdvanceTransfer()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    PacedTransferExecution transfer;
    require(transfer.start({burn(10)}, runtime, tank, tenSecondPacing()),
            "transfer starts before invalid delta checks");

    require(transfer.advance(-1.0, runtime, tank) == 0,
            "negative wall-clock delta is rejected");
    require(transfer.advance(
                std::numeric_limits<double>::infinity(), runtime, tank) == 0,
            "non-finite wall-clock delta is rejected");
    require(transfer.elapsedSteps() == 0 && runtime.totalSteps() == 0,
            "invalid deltas do not mutate transfer or simulation progress");
}

void testCancellationStopsPacedTransfer()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    PacedTransferExecution transfer;
    require(transfer.start({burn(240)}, runtime, tank, tenSecondPacing()),
            "transfer starts before cancellation");
    require(transfer.advance(2.5, runtime, tank) == 60,
            "transfer advances before cancellation");

    require(transfer.cancel(runtime), "active paced transfer can be cancelled");
    require(transfer.status() == PacedTransferExecution::Status::Aborted,
            "cancelled transfer reports aborted status");
    require(runtime.thrustAcceleration().x == 0.0
                && runtime.thrustAcceleration().y == 0.0,
            "cancellation clears active thrust");
    require(transfer.advance(5.0, runtime, tank) == 0,
            "cancelled transfer cannot resume implicitly");
}


void testInvalidReplacementPreservesRunningTransfer()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    PacedTransferExecution transfer;
    require(transfer.start({burn(240)}, runtime, tank, tenSecondPacing()),
            "initial transfer starts");

    require(!transfer.start({burn(0)}, runtime, tank, tenSecondPacing()),
            "invalid replacement is rejected");
    require(transfer.status() == PacedTransferExecution::Status::Running
                && transfer.totalSteps() == 240,
            "invalid replacement leaves the active transfer unchanged");
}

void testFuelFailurePropagatesAsTransferAbort()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(1.0, 0.00001);
    PacedTransferExecution transfer;
    require(transfer.start({burn(1)}, runtime, tank, tenSecondPacing()),
            "one-step transfer starts before fuel check");

    require(transfer.advance(10.01, runtime, tank) == 0,
            "unfunded transfer step is not integrated");
    require(transfer.status() == PacedTransferExecution::Status::Aborted,
            "underlying fuel failure aborts paced transfer");
    require(transfer.elapsedSteps() == 0 && runtime.totalSteps() == 0,
            "failed transfer does not report or integrate a step");
    require(tank.propellantMassKg() == 0.00001,
            "failed transfer does not consume unavailable propellant");
}

} // namespace

int main()
{
    testPacingAdvancesExactFixedSteps();
    testFractionalStepCreditIsRetained();
    testInvalidDeltaDoesNotAdvanceTransfer();
    testCancellationStopsPacedTransfer();
    testInvalidReplacementPreservesRunningTransfer();
    testFuelFailurePropagatesAsTransferAbort();

    std::cout << "All Orbit Janitor paced-transfer tests passed.\n";
    return EXIT_SUCCESS;
}
