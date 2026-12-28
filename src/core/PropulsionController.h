#pragma once

#include "OrbitalRuntime.h"
#include "PropellantTank.h"
#include "LateralSteering.h"

namespace orbit::core {

// Applies lateral thrust for one caller-defined frame interval. Thruster
// force, propellant mass flow, satellite mass, and frame duration are inputs;
// this class does not invent component performance or fuel-balance values.
// The caller must advance the runtime by the same duration before issuing
// the next frame command. Runtime acceleration persists until the next call;
// a neutral command clears it.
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
