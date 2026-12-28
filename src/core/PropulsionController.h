#pragma once

#include "OrbitalRuntime.h"
#include "PropellantTank.h"
#include "LateralSteering.h"

namespace orbit::core {

// Applies lateral thrust for one caller-defined frame interval. Thruster
// force, propellant mass flow, satellite mass, and frame duration are inputs;
// this class does not invent component performance or fuel-balance values.
//
// A successful non-neutral command consumes propellant and updates runtime
// acceleration. Invalid inputs are rejected without mutation. If the tank
// cannot fund the requested burn, thrust is cleared to prevent fuel-free
// acceleration from persisting in the runtime.
class PropulsionController final {
public:
    [[nodiscard]] static bool applyLateralThrust(
        OrbitalRuntime &runtime,
        PropellantTank &tank,
        LateralSteeringDirection direction,
        double thrustForceNewtons,
        double propellantMassFlowKgPerSecond,
        double totalSatelliteMassKg,
        double frameDurationSeconds
    ) noexcept;
};

} // namespace orbit::core
