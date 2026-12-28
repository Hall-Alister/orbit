#pragma once

#include "LateralSteering.h"
#include "OrbitalRuntime.h"

namespace orbit::core {

// Holds the current player flight intent and translates it into a command for
// the orbital runtime. Input devices and key bindings remain in the app layer.
//
// The caller supplies acceleration magnitude. This class does not define
// thruster performance, fuel consumption, mass conversion, or repeat timing.
class FlightCommandController final {
public:
    [[nodiscard]] bool setLateralSteering(LateralSteeringDirection direction) noexcept;
    void clearLateralSteering() noexcept;

    [[nodiscard]] LateralSteeringDirection lateralSteering() const noexcept;

    // Resolves the current intent against the runtime's current velocity and
    // applies the resulting acceleration. Invalid commands leave the runtime
    // input unchanged.
    [[nodiscard]] bool apply(
        OrbitalRuntime &runtime,
        double accelerationMagnitudeKmPerSecondSquared
    ) const noexcept;

private:
    LateralSteeringDirection lateralSteering_ = LateralSteeringDirection::None;
};

} // namespace orbit::core
