#include "PacedTransferExecution.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace orbit::core {

namespace {
// Whole steps must not be lost when several fractional wall-clock updates add
// up to an exact step with tiny floating-point error (for example 0.4 + 0.6).
constexpr double StepCreditEpsilon = 1e-9;
}

bool PacedTransferExecution::start(
    std::vector<TransferBurn> burns,
    const OrbitalRuntime &runtime,
    const PropellantTank &tank,
    const TransferPacingSettings &settings
) noexcept
{
    if (runtime.isFaulted() || !tank.isValid() || burns.empty()) {
        return false;
    }

    TransferBurnSequence candidate;
    if (!candidate.start(std::move(burns))) {
        return false;
    }

    const double stepSeconds = runtime.fixedStepSeconds();
    const double simulationDuration =
        static_cast<double>(candidate.totalSteps()) * stepSeconds;
    const auto pacing = calculateTransferPacing(simulationDuration, settings);

    if (!std::isfinite(stepSeconds) || stepSeconds <= 0.0
        || !std::isfinite(simulationDuration) || simulationDuration <= 0.0
        || !pacing) {
        return false;
    }

    sequence_ = std::move(candidate);
    fixedStepSeconds_ = stepSeconds;
    simulationRate_ = pacing->simulationSecondsPerRealSecond;
    realDurationSeconds_ = pacing->realDurationSeconds;
    fractionalStepCredit_ = 0.0;
    status_ = Status::Running;
    return true;
}

std::uint32_t PacedTransferExecution::advance(
    double realDeltaSeconds,
    OrbitalRuntime &runtime,
    PropellantTank &tank
) noexcept
{
    if (status_ != Status::Running || !std::isfinite(realDeltaSeconds)
        || realDeltaSeconds < 0.0 || runtime.isFaulted()
        || runtime.fixedStepSeconds() != fixedStepSeconds_) {
        return 0;
    }

    if (realDeltaSeconds == 0.0) {
        return 0;
    }

    const double addedCredit =
        realDeltaSeconds * simulationRate_ / fixedStepSeconds_;
    if (!std::isfinite(addedCredit)
        || !std::isfinite(fractionalStepCredit_ + addedCredit)) {
        status_ = Status::Aborted;
        return 0;
    }

    fractionalStepCredit_ += addedCredit;
    const double wholeStepLimit = std::min(
        static_cast<double>(sequence_.remainingSteps()),
        static_cast<double>(std::numeric_limits<std::uint32_t>::max()));
    const double boundedWholeSteps = std::min(
        std::floor(fractionalStepCredit_ + StepCreditEpsilon),
        wholeStepLimit);
    const std::uint64_t wholeSteps =
        static_cast<std::uint64_t>(boundedWholeSteps);

    std::uint32_t completed = 0;
    for (std::uint64_t step = 0; step < wholeSteps; ++step) {
        if (!sequence_.advanceOneStep(runtime, tank)) {
            status_ = Status::Aborted;
            fractionalStepCredit_ = 0.0;
            return completed;
        }
        ++completed;
    }
    fractionalStepCredit_ = std::max(
        0.0, fractionalStepCredit_ - static_cast<double>(wholeSteps));

    if (sequence_.status() == TransferBurnSequence::Status::Completed) {
        fractionalStepCredit_ = 0.0;
        status_ = Status::Completed;
    }

    return completed;
}

bool PacedTransferExecution::cancel(OrbitalRuntime &runtime) noexcept
{
    if (status_ != Status::Running || !sequence_.cancel(runtime)) {
        return false;
    }

    fractionalStepCredit_ = 0.0;
    status_ = Status::Aborted;
    return true;
}

PacedTransferExecution::Status PacedTransferExecution::status() const noexcept
{
    return status_;
}

std::uint64_t PacedTransferExecution::elapsedSteps() const noexcept
{
    return sequence_.elapsedSteps();
}

std::uint64_t PacedTransferExecution::totalSteps() const noexcept
{
    return sequence_.totalSteps();
}

double PacedTransferExecution::progress() const noexcept
{
    if (totalSteps() == 0) {
        return 0.0;
    }
    return static_cast<double>(elapsedSteps())
        / static_cast<double>(totalSteps());
}

double PacedTransferExecution::realDurationSeconds() const noexcept
{
    return realDurationSeconds_;
}

double PacedTransferExecution::simulationSecondsPerRealSecond() const noexcept
{
    return simulationRate_;
}

} // namespace orbit::core
