#include "TransferBurnSequence.h"

#include "PropulsionController.h"

#include <cmath>
#include <limits>
#include <utility>

namespace orbit::core {

bool TransferBurnSequence::start(std::vector<TransferBurn> burns) noexcept
{
    if (burns.empty()) {
        return false;
    }

    std::uint64_t requestedSteps = 0;
    for (const TransferBurn &burn : burns) {
        if (!isValidBurn(burn)
            || burn.simulationSteps
                > std::numeric_limits<std::uint64_t>::max() - requestedSteps) {
            return false;
        }
        requestedSteps += burn.simulationSteps;
    }

    burns_ = std::move(burns);
    currentBurnIndex_ = 0;
    currentBurnElapsedSteps_ = 0;
    elapsedSteps_ = 0;
    totalSteps_ = requestedSteps;
    status_ = Status::Running;
    return true;
}

bool TransferBurnSequence::advanceOneStep(
    OrbitalRuntime &runtime,
    PropellantTank &tank
) noexcept
{
    if (status_ != Status::Running || runtime.isFaulted()
        || !tank.isValid() || currentBurnIndex_ >= burns_.size()) {
        return false;
    }

    const TransferBurn &burn = burns_[currentBurnIndex_];
    const double totalMassKg =
        burn.nonPropellantSatelliteMassKg + tank.propellantMassKg();

    const double stepDurationSeconds = runtime.fixedStepSeconds();
    const double propellantCostKg =
        burn.propellantMassFlowKgPerSecond * stepDurationSeconds;

    if (!std::isfinite(totalMassKg) || totalMassKg <= 0.0
        || !std::isfinite(propellantCostKg) || propellantCostKg <= 0.0
        || !PropulsionController::applyLateralThrust(
            runtime,
            tank,
            burn.direction,
            burn.thrustForceNewtons,
            burn.propellantMassFlowKgPerSecond,
            totalMassKg,
            stepDurationSeconds)) {
        status_ = Status::Aborted;
        return false;
    }

    if (runtime.advanceFixedSteps(1) != 1) {
        // The integrator rejected this step. Restore the fuel charge because
        // no physical simulation step was committed.
        (void)tank.refill(propellantCostKg);
        (void)runtime.setThrustAcceleration({});
        status_ = Status::Aborted;
        return false;
    }

    ++currentBurnElapsedSteps_;
    ++elapsedSteps_;

    if (currentBurnElapsedSteps_ >= burn.simulationSteps) {
        ++currentBurnIndex_;
        currentBurnElapsedSteps_ = 0;

        if (currentBurnIndex_ >= burns_.size()) {
            runtime.setThrustAcceleration({});
            status_ = Status::Completed;
        }
    }

    return true;
}

bool TransferBurnSequence::cancel(OrbitalRuntime &runtime) noexcept
{
    if (status_ != Status::Running) {
        return false;
    }

    runtime.setThrustAcceleration({});
    status_ = Status::Aborted;
    return true;
}

TransferBurnSequence::Status TransferBurnSequence::status() const noexcept
{
    return status_;
}

std::uint64_t TransferBurnSequence::elapsedSteps() const noexcept
{
    return elapsedSteps_;
}

std::uint64_t TransferBurnSequence::totalSteps() const noexcept
{
    return totalSteps_;
}

std::uint64_t TransferBurnSequence::remainingSteps() const noexcept
{
    return totalSteps_ - elapsedSteps_;
}

bool TransferBurnSequence::isValidBurn(const TransferBurn &burn) noexcept
{
    return burn.simulationSteps > 0
        && (burn.direction == LateralSteeringDirection::Left
            || burn.direction == LateralSteeringDirection::Right)
        && std::isfinite(burn.thrustForceNewtons)
        && burn.thrustForceNewtons > 0.0
        && std::isfinite(burn.propellantMassFlowKgPerSecond)
        && burn.propellantMassFlowKgPerSecond > 0.0
        && std::isfinite(burn.nonPropellantSatelliteMassKg)
        && burn.nonPropellantSatelliteMassKg > 0.0;
}

} // namespace orbit::core
