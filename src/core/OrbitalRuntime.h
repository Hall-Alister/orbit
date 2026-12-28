#pragma once

#include "OrbitalSimulation.h"
#include "SimulationClock.h"

#include <cstdint>

namespace orbit::core {

// Drives the orbital integrator using the bounded fixed-step clock.
// The runtime is independent of Qt and deliberately knows nothing about
// player input, fuel, collision handling, or transfer planning.
class OrbitalRuntime final {
public:
    enum class Status {
        Ready,
        Faulted
    };

    explicit OrbitalRuntime(
        OrbitalState initialState,
        SimulationClock clock = SimulationClock{},
        OrbitalSimulation simulation = OrbitalSimulation{}
    ) noexcept;

    // Advances as many fixed steps as the clock permits for this frame.
    // Returns only the number of steps successfully integrated.
    [[nodiscard]] std::uint32_t advance(double frameDeltaSeconds) noexcept;

    // Executes an exact number of fixed steps without using the render-frame
    // accumulator. Any partial render-frame time is discarded. Intended for
    // deterministic gameplay sequences and tests.
    [[nodiscard]] std::uint32_t advanceFixedSteps(std::uint32_t steps) noexcept;

    // Rejects non-finite thrust without changing the current input.
    [[nodiscard]] bool setThrustAcceleration(
        Vector2 accelerationKmPerSecondSquared
    ) noexcept;

    // Replaces the state and clears accumulated time, counters, and faults.
    [[nodiscard]] bool reset(const OrbitalState &initialState) noexcept;

    [[nodiscard]] const OrbitalState &state() const noexcept;
    [[nodiscard]] Vector2 thrustAcceleration() const noexcept;
    [[nodiscard]] Status status() const noexcept;
    [[nodiscard]] bool isFaulted() const noexcept;
    [[nodiscard]] double fixedStepSeconds() const noexcept;
    [[nodiscard]] double simulatedSeconds() const noexcept;
    [[nodiscard]] std::uint64_t totalSteps() const noexcept;

private:
    [[nodiscard]] std::uint32_t integrateFixedSteps(std::uint32_t steps) noexcept;
    [[nodiscard]] static bool isUsableState(const OrbitalState &state) noexcept;

    SimulationClock clock_;
    OrbitalSimulation simulation_;
    OrbitalState state_;
    Vector2 thrustAcceleration_{};
    Status status_ = Status::Ready;
    double simulatedSeconds_ = 0.0;
    std::uint64_t totalSteps_ = 0;
};

} // namespace orbit::core
