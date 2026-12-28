#pragma once

#include "TransferBurnSequence.h"
#include "TransferPacing.h"

#include <cstdint>
#include <vector>

namespace orbit::core {

// Wall-clock adapter for a caller-authored transfer. It applies the pacing
// rate to the existing fixed-step executor; it does not plan a trajectory.
class PacedTransferExecution final {
public:
    enum class Status {
        Idle,
        Running,
        Completed,
        Aborted
    };

    [[nodiscard]] bool start(
        std::vector<TransferBurn> burns,
        const OrbitalRuntime &runtime,
        const PropellantTank &tank,
        const TransferPacingSettings &settings = {}
    ) noexcept;

    // Advances by elapsed wall-clock seconds and executes only whole fixed
    // simulation steps. Fractional step credit is retained between updates.
    [[nodiscard]] std::uint32_t advance(
        double realDeltaSeconds,
        OrbitalRuntime &runtime,
        PropellantTank &tank
    ) noexcept;

    [[nodiscard]] bool cancel(OrbitalRuntime &runtime) noexcept;

    [[nodiscard]] Status status() const noexcept;
    [[nodiscard]] std::uint64_t elapsedSteps() const noexcept;
    [[nodiscard]] std::uint64_t totalSteps() const noexcept;
    [[nodiscard]] double progress() const noexcept;
    [[nodiscard]] double realDurationSeconds() const noexcept;
    [[nodiscard]] double simulationSecondsPerRealSecond() const noexcept;

private:
    TransferBurnSequence sequence_;
    double fixedStepSeconds_ = 0.0;
    double simulationRate_ = 0.0;
    double realDurationSeconds_ = 0.0;
    double fractionalStepCredit_ = 0.0;
    Status status_ = Status::Idle;
};

} // namespace orbit::core
