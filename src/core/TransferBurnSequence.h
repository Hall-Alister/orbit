#pragma once

#include "OrbitalRuntime.h"
#include "PropellantTank.h"
#include "LateralSteering.h"

#include <cstdint>
#include <vector>

namespace orbit::core {

// A caller-authored burn segment. This is an execution input, not a
// trajectory solver: the game/navigation layer must supply the sequence.
struct TransferBurn final {
    std::uint64_t simulationSteps = 0;
    LateralSteeringDirection direction = LateralSteeringDirection::None;
    double thrustForceNewtons = 0.0;
    double propellantMassFlowKgPerSecond = 0.0;
    // Sum of all non-propellant mass sources (dry structure + installed parts).
    // Current tank mass is added for each step so changing fuel mass is tracked.
    double nonPropellantSatelliteMassKg = 0.0;
};

class TransferBurnSequence final {
public:
    enum class Status {
        Idle,
        Running,
        Completed,
        Aborted
    };

    // Replaces the current sequence only when every segment is valid.
    [[nodiscard]] bool start(std::vector<TransferBurn> burns) noexcept;

    // Executes exactly one fixed simulation step. The caller controls real-time
    // pacing by deciding when to call this method.
    [[nodiscard]] bool advanceOneStep(
        OrbitalRuntime &runtime,
        PropellantTank &tank
    ) noexcept;

    // Stops an active sequence and clears runtime thrust.
    [[nodiscard]] bool cancel(OrbitalRuntime &runtime) noexcept;

    [[nodiscard]] Status status() const noexcept;
    [[nodiscard]] std::uint64_t elapsedSteps() const noexcept;
    [[nodiscard]] std::uint64_t totalSteps() const noexcept;
    [[nodiscard]] std::uint64_t remainingSteps() const noexcept;

private:
    [[nodiscard]] static bool isValidBurn(const TransferBurn &burn) noexcept;

    std::vector<TransferBurn> burns_;
    std::size_t currentBurnIndex_ = 0;
    std::uint64_t currentBurnElapsedSteps_ = 0;
    std::uint64_t elapsedSteps_ = 0;
    std::uint64_t totalSteps_ = 0;
    Status status_ = Status::Idle;
};

} // namespace orbit::core
