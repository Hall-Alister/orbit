#include "core/PrototypeNavigation.h"
#include "core/PacedTransferExecution.h"
#include "core/OrbitalElements.h"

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

OrbitalState movingState()
{
    return {{7000.0, 0.0}, {0.0, 7.5}};
}

PrototypeNavigationSettings shortBurnSettings()
{
    PrototypeNavigationSettings settings;
    settings.burnSteps = 240;
    return settings;
}

TransferPacingSettings oneSecondPacing()
{
    TransferPacingSettings settings;
    settings.minimumRealSeconds = 1.0;
    settings.maximumRealSeconds = 1.0;
    settings.referenceTransferSeconds = 1.0;
    return settings;
}

void testBuildsTwoInspectablePlans()
{
    const PropellantTank tank(10.0, 5.0);
    const auto plans = buildPrototypeTransferPlans(
        movingState(), tank, 1.0 / 120.0, shortBurnSettings(), oneSecondPacing());

    require(plans.size() == 2, "two prototype transfer options are available");
    const PrototypeTransferPlan &outbound = plans[0];
    require(outbound.id == PrototypeTransferId::OutboundArc,
            "first option is the outbound arc");
    require(outbound.direction == LateralSteeringDirection::Right,
            "outbound arc uses right lateral thrust");
    require(outbound.available, "outbound plan is available with fuel");
    require(outbound.simulationSteps == 240, "outbound plan exposes burn steps");
    require(std::abs(outbound.propellantCostKg - 0.04) < 1e-12,
            "outbound plan exposes propellant cost");
    require(std::abs(outbound.realDurationSeconds - 1.0) < 1e-12,
            "outbound plan exposes paced real duration");
    require(outbound.burns.size() == 1, "outbound plan has one explicit burn segment");
    require(outbound.burns[0].simulationSteps == 240
                && outbound.burns[0].direction == LateralSteeringDirection::Right
                && outbound.burns[0].thrustForceNewtons == 100.0
                && outbound.burns[0].propellantMassFlowKgPerSecond == 0.02
                && outbound.burns[0].nonPropellantSatelliteMassKg == 100.0,
            "outbound burn uses the supplied prototype settings");

    const PrototypeTransferPlan &inbound = plans[1];
    require(inbound.id == PrototypeTransferId::InboundArc,
            "second option is the inbound arc");
    require(inbound.direction == LateralSteeringDirection::Left,
            "inbound arc uses left lateral thrust");
    require(inbound.available, "inbound plan is available with fuel");
    require(inbound.burns.size() == 1
                && inbound.burns[0].direction == LateralSteeringDirection::Left,
            "inbound plan supplies a left burn");

    TransferBurnSequence sequence;
    require(sequence.start(outbound.burns),
            "the supplied outbound plan is a valid burn sequence");
}

void testUnavailablePlansDoNotSupplyBurnSequences()
{
    const PropellantTank lowFuel(1.0, 0.01);
    const auto lowFuelPlans = buildPrototypeTransferPlans(
        movingState(), lowFuel, 1.0 / 120.0, shortBurnSettings(), oneSecondPacing());
    require(!lowFuelPlans[0].available && !lowFuelPlans[1].available,
            "plans are unavailable when propellant is insufficient");
    require(lowFuelPlans[0].burns.empty() && lowFuelPlans[1].burns.empty(),
            "unavailable plans do not supply burn sequences");

    PrototypeNavigationSettings invalidSettings = shortBurnSettings();
    invalidSettings.burnSteps = 0;
    const PropellantTank tank(10.0, 5.0);
    const auto invalidPlans = buildPrototypeTransferPlans(
        movingState(), tank, 1.0 / 120.0, invalidSettings, oneSecondPacing());
    require(!invalidPlans[0].available && !invalidPlans[1].available,
            "invalid navigation settings produce unavailable plans");

    const OrbitalState invalidState{{0.0, 0.0}, {0.0, 0.0}};
    const auto invalidStatePlans = buildPrototypeTransferPlans(
        invalidState, tank, 1.0 / 120.0, shortBurnSettings(), oneSecondPacing());
    require(!invalidStatePlans[0].available
                && !invalidStatePlans[1].available,
            "invalid orbital state produces unavailable plans");
}

void testCommitChangesOrbitContinuouslyAndUsesFuel()
{
    OrbitalRuntime runtime(movingState());
    PropellantTank tank(10.0, 5.0);
    const auto plans = buildPrototypeTransferPlans(
        runtime.state(), tank, runtime.fixedStepSeconds(),
        shortBurnSettings(), oneSecondPacing());
    require(plans[0].available, "outbound plan is available before commit");

    const OrbitalState initial = runtime.state();
    PacedTransferExecution transfer;
    require(transfer.start(plans[0].burns, runtime, tank, oneSecondPacing()),
            "caller can commit an explicit prototype plan");

    require(transfer.advance(0.5, runtime, tank) == 120,
            "half of the paced transfer advances half the fixed steps");
    require(runtime.totalSteps() == 120,
            "partial commit has integrated the first half of the transfer");
    require(std::abs(tank.propellantMassKg() - 4.98) < 1e-12,
            "partial commit consumes the expected propellant");

    const OrbitalState midpoint = runtime.state();
    require(midpoint.positionKm.x != initial.positionKm.x
                || midpoint.positionKm.y != initial.positionKm.y,
            "partial commit has moved the satellite continuously");

    require(transfer.advance(0.5, runtime, tank) == 120,
            "remaining wall time advances the rest of the plan");
    require(transfer.status() == PacedTransferExecution::Status::Completed,
            "commit completes after the last fixed step");
    require(runtime.totalSteps() == 240,
            "runtime integrated exactly the authored burn steps");
    require(std::abs(tank.propellantMassKg() - 4.96) < 1e-12,
            "completed commit consumes the estimated propellant");

    const auto elements = calculateOrbitalElements(runtime.state());
    require(elements && elements->eccentricity > 0.0,
            "completed commit leaves a changed non-circular orbit");
    require(runtime.state().positionKm.x != initial.positionKm.x
                || runtime.state().positionKm.y != initial.positionKm.y,
            "commit changes the orbit by integration, not a teleport");
}

} // namespace

int main()
{
    testBuildsTwoInspectablePlans();
    testUnavailablePlansDoNotSupplyBurnSequences();
    testCommitChangesOrbitContinuouslyAndUsesFuel();

    std::cout << "All Orbit Janitor prototype-navigation tests passed.\n";
    return EXIT_SUCCESS;
}
