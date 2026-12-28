#pragma once

#include "LateralSteering.h"
#include "OrbitalRuntime.h"

namespace orbit::core {

// Holds the current player flight intent and translates it into a command for
// the orbital runtime. Input devices and key bindings remain in the app layer.
//
// The caller supplies thrust force and total satellite mass. This class does
// not define thruster performance, fuel consumption, mass composition, or
// input-repeat timing.
class FlightCommandController final {
public:
    [[nodiscard]] bool setLateralSteering(LateralSteeringDirection direction) noexcept;
    void clearLateralSteering() noexcept;

    [[nodiscard]] LateralSteeringDirection lateralSteering() const noexcept;

    // Resolves the current intent against runtime velocity, converts force
    // and mass to acceleration, and applies it. Invalid inputs leave the
    // runtime's previous thrust acceleration unchanged.
    [[nodiscard]] bool apply(
        OrbitalRuntime &runtime,
        double thrustForceNewtons,
        double totalMassKg
    ) const noexcept;

private:
    LateralSteeringDirection lateralSteering_ = LateralSteeringDirection::None;
};

} // namespace orbit::core
