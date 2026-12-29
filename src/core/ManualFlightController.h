#pragma once

#include "LateralSteering.h"
#include "OrbitalRuntime.h"
#include "PropellantTank.h"

#include <cstdint>

namespace orbit::core {

struct ManualFlightResult final {
    std::uint32_t stepsIntegrated = 0;
    double propellantUsedKg = 0.0;
    bool thrustApplied = false;
    bool fuelExhausted = false;
};

// Advances ordinary flight with optional held lateral steering. The caller
// supplies thruster force, propellant mass flow, non-propellant mass, and a
// prototype simulation-rate scale. Propellant is consumed only for fixed
// simulation steps that actually receive thrust. Manual steering clears when
// the command is neutral or when the tank cannot fund another step.
class ManualFlightController final {
public:
    static constexpr double MaximumWallFrameSeconds = 0.25;
    static constexpr std::uint32_t DefaultMaximumStepsPerUpdate = 240;

    explicit ManualFlightController(
        double fixedStepSeconds = SimulationClock::DefaultFixedStepSeconds,
        std::uint32_t maximumStepsPerUpdate = DefaultMaximumStepsPerUpdate
    ) noexcept;

    [[nodiscard]] ManualFlightResult advance(
        double wallDeltaSeconds,
        double simulationTimeScale,
        OrbitalRuntime &runtime,
        PropellantTank &tank,
        LateralSteeringDirection steering,
        double thrustForceNewtons,
        double propellantMassFlowKgPerSecond,
        double nonPropellantSatelliteMassKg
    ) noexcept;

    void reset() noexcept;

    [[nodiscard]] double fixedStepSeconds() const noexcept;
    [[nodiscard]] bool fuelExhausted() const noexcept;

private:
    double fixedStepSeconds_;
    std::uint32_t maximumStepsPerUpdate_;
    double accumulatorSeconds_ = 0.0;
    bool fuelExhausted_ = false;
};

} // namespace orbit::core
