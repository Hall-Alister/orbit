#include "PrototypeNavigation.h"

#include <cmath>

namespace orbit::core {

namespace {

struct TransferDescriptor final {
    PrototypeTransferId id;
    LateralSteeringDirection direction;
};

constexpr std::array<TransferDescriptor, PrototypeTransferOptionCount> TransferDescriptors{{
    {PrototypeTransferId::OutboundArc, LateralSteeringDirection::Right},
    {PrototypeTransferId::InboundArc, LateralSteeringDirection::Left},
}};

} // namespace

bool PrototypeNavigationSettings::isValid() const noexcept
{
    return std::isfinite(thrustForceNewtons) && thrustForceNewtons > 0.0
        && std::isfinite(propellantMassFlowKgPerSecond)
        && propellantMassFlowKgPerSecond > 0.0
        && std::isfinite(nonPropellantSatelliteMassKg)
        && nonPropellantSatelliteMassKg > 0.0
        && burnSteps > 0;
}

std::array<PrototypeTransferPlan, PrototypeTransferOptionCount>
buildPrototypeTransferPlans(
    const OrbitalState &state,
    const PropellantTank &tank,
    double fixedStepSeconds,
    const PrototypeNavigationSettings &settings,
    const TransferPacingSettings &pacingSettings
) noexcept
{
    std::array<PrototypeTransferPlan, PrototypeTransferOptionCount> plans{};

    const double radiusKm = std::hypot(state.positionKm.x, state.positionKm.y);
    const bool stateValid = state.isFinite()
        && std::isfinite(radiusKm) && radiusKm > 0.0;
    const bool stepValid = std::isfinite(fixedStepSeconds) && fixedStepSeconds > 0.0;
    const bool settingsValid = settings.isValid();
    const bool tankValid = tank.isValid();

    for (std::size_t index = 0; index < plans.size(); ++index) {
        PrototypeTransferPlan &plan = plans[index];
        plan.id = TransferDescriptors[index].id;
        plan.direction = TransferDescriptors[index].direction;

        if (!settingsValid || !stepValid) {
            continue;
        }

        plan.simulationSteps = settings.burnSteps;
        plan.simulationDurationSeconds =
            static_cast<double>(plan.simulationSteps) * fixedStepSeconds;
        plan.propellantCostKg =
            settings.propellantMassFlowKgPerSecond * plan.simulationDurationSeconds;

        const auto pacing = calculateTransferPacing(
            plan.simulationDurationSeconds, pacingSettings);
        if (pacing) {
            plan.realDurationSeconds = pacing->realDurationSeconds;
        }

        const bool timingValid = std::isfinite(plan.realDurationSeconds)
            && plan.realDurationSeconds > 0.0;
        const bool costValid = std::isfinite(plan.propellantCostKg)
            && plan.propellantCostKg > 0.0;
        const bool hasEnoughPropellant = tankValid
            && plan.propellantCostKg <= tank.propellantMassKg();

        plan.available = stateValid && tankValid && timingValid && costValid
            && hasEnoughPropellant;

        if (plan.available) {
            plan.burns.push_back(TransferBurn{
                plan.simulationSteps,
                plan.direction,
                settings.thrustForceNewtons,
                settings.propellantMassFlowKgPerSecond,
                settings.nonPropellantSatelliteMassKg
            });
        }
    }

    return plans;
}

} // namespace orbit::core
