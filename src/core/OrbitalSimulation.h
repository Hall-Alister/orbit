#pragma once

#include "Vector2.h"

namespace orbit::core {

// Position is measured from Earth's centre in kilometres.
// Velocity is measured in kilometres per second.
struct OrbitalState final {
    Vector2 positionKm{};
    Vector2 velocityKmPerSecond{};

    [[nodiscard]] bool isFinite() const noexcept
    {
        return positionKm.isFinite() && velocityKmPerSecond.isFinite();
    }
};

// Two-dimensional Earth-centred point-mass gravity with a constant
// thrust-acceleration input over each integration step.
//
// The caller owns thrust, fuel, mass, collision, and fixed-step policy.
// This class only advances the translational state.
class OrbitalSimulation final {
public:
    // NASA Earth Fact Sheet rounds GM to 398600 km^3/s^2.
    static constexpr double EarthGravitationalParameterKm3PerSecond2 = 398600.0;

    explicit OrbitalSimulation(
        double gravitationalParameterKm3PerSecond2 =
            EarthGravitationalParameterKm3PerSecond2
    ) noexcept;

    [[nodiscard]] bool isValid() const noexcept;

    // Advances using a kick-drift-kick (velocity-Verlet) step.
    // thrustAcceleration is in km/s^2 and is treated as constant during
    // this step. On invalid input or an invalid intermediate state,
    // returns false and leaves state unchanged.
    [[nodiscard]] bool advance(
        OrbitalState &state,
        Vector2 thrustAccelerationKmPerSecondSquared,
        double deltaSeconds
    ) const noexcept;

private:
    [[nodiscard]] bool accelerationAt(
        Vector2 positionKm,
        Vector2 thrustAccelerationKmPerSecondSquared,
        Vector2 &accelerationKmPerSecondSquared
    ) const noexcept;

    double gravitationalParameterKm3PerSecond2_;
};

} // namespace orbit::core
