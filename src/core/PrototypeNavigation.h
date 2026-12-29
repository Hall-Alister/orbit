#pragma once

#include "LateralSteering.h"
#include "OrbitalSimulation.h"
#include "PropellantTank.h"
#include "TransferBurnSequence.h"
#include "TransferPacing.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace orbit::core {

// Prototype-only transfer options. Final destinations, manual waypoint mapping,
// route geometry, and balance values remain open design decisions.
enum class PrototypeTransferId {
    OutboundArc,
    InboundArc
};

struct PrototypeNavigationSettings final {
    double thrustForceNewtons = 100.0;
    double propellantMassFlowKgPerSecond = 0.02;
    double nonPropellantSatelliteMassKg = 100.0;
    std::uint64_t burnSteps = 24000;

    [[nodiscard]] bool isValid() const noexcept;
};

struct PrototypeTransferPlan final {
    PrototypeTransferId id = PrototypeTransferId::OutboundArc;
    LateralSteeringDirection direction = LateralSteeringDirection::None;
    std::uint64_t simulationSteps = 0;
    double simulationDurationSeconds = 0.0;
    double realDurationSeconds = 0.0;
    double propellantCostKg = 0.0;
    std::vector<TransferBurn> burns;
    bool available = false;
};

inline constexpr std::size_t PrototypeTransferOptionCount = 2;

// Builds the small set of inspectable prototype arc plans. A plan is available
// only when the state, propulsion settings, pacing settings, and tank can all
// support its explicit burn sequence. The caller still decides whether to
// commit the plan; this layer never changes the orbital state.
[[nodiscard]] std::array<PrototypeTransferPlan, PrototypeTransferOptionCount>
buildPrototypeTransferPlans(
    const OrbitalState &state,
    const PropellantTank &tank,
    double fixedStepSeconds,
    const PrototypeNavigationSettings &settings = {},
    const TransferPacingSettings &pacingSettings = {}
) noexcept;

} // namespace orbit::core
