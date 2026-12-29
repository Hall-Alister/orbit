#include "OrbitalTrajectory.h"

#include "OrbitalRuntime.h"
#include "TransferBurnSequence.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace orbit::core {

std::vector<Vector2> sampleOrbitalPath(
    const OrbitalState &state,
    std::size_t sampleCount
) noexcept
{
    std::vector<Vector2> points;
    if (sampleCount < 3 || !state.isFinite()) {
        return points;
    }

    const auto elements = calculateOrbitalElements(state);
    if (!elements || !elements->isBound || !elements->semiMajorAxisKm) {
        return points;
    }

    const double semiMajorAxisKm = *elements->semiMajorAxisKm;
    const double eccentricity = elements->eccentricity;
    if (!std::isfinite(semiMajorAxisKm) || semiMajorAxisKm <= 0.0
        || !std::isfinite(eccentricity) || eccentricity < 0.0
        || eccentricity >= 1.0) {
        return points;
    }

    Vector2 periapsisDirection{};
    const double eccentricityVectorLength = elements->eccentricityVector.length();
    if (std::isfinite(eccentricityVectorLength)
        && eccentricityVectorLength > 1e-12) {
        periapsisDirection =
            elements->eccentricityVector / eccentricityVectorLength;
    } else {
        const double radiusKm = std::hypot(
            state.positionKm.x, state.positionKm.y);
        if (!std::isfinite(radiusKm) || radiusKm <= 0.0) {
            return points;
        }
        periapsisDirection = state.positionKm / radiusKm;
    }

    if (!periapsisDirection.isFinite()) {
        return points;
    }

    const Vector2 perpendicularDirection{
        -periapsisDirection.y,
        periapsisDirection.x
    };
    const double semiMinorAxisKm =
        semiMajorAxisKm * std::sqrt(std::max(0.0, 1.0 - eccentricity * eccentricity));
    if (!std::isfinite(semiMinorAxisKm) || semiMinorAxisKm <= 0.0) {
        return points;
    }

    points.reserve(sampleCount);
    for (std::size_t index = 0; index < sampleCount; ++index) {
        const double eccentricAnomaly =
            2.0 * std::numbers::pi
            * static_cast<double>(index)
            / static_cast<double>(sampleCount);
        const double localXKm =
            semiMajorAxisKm * (std::cos(eccentricAnomaly) - eccentricity);
        const double localYKm =
            semiMinorAxisKm * std::sin(eccentricAnomaly);
        const Vector2 pointKm =
            periapsisDirection * localXKm
            + perpendicularDirection * localYKm;
        if (!pointKm.isFinite()) {
            points.clear();
            return points;
        }
        points.push_back(pointKm);
    }

    return points;
}

TransferTrajectoryPreview buildPrototypeTransferPreview(
    const OrbitalState &state,
    const PropellantTank &tank,
    double fixedStepSeconds,
    const PrototypeTransferPlan &plan,
    std::size_t sampleCount
) noexcept
{
    TransferTrajectoryPreview preview;
    if (!plan.available || plan.burns.empty()
        || !std::isfinite(fixedStepSeconds) || fixedStepSeconds <= 0.0
        || !tank.isValid() || !state.isFinite()) {
        return preview;
    }

    const double radiusKm = std::hypot(state.positionKm.x, state.positionKm.y);
    if (!std::isfinite(radiusKm) || radiusKm <= 0.0) {
        return preview;
    }

    OrbitalRuntime previewRuntime(
        state, SimulationClock(fixedStepSeconds));
    if (previewRuntime.isFaulted()) {
        return preview;
    }

    PropellantTank previewTank(
        tank.capacityKg(), tank.propellantMassKg());
    TransferBurnSequence sequence;
    if (!sequence.start(plan.burns)) {
        return preview;
    }

    const std::uint64_t totalSteps = sequence.totalSteps();
    if (totalSteps == 0) {
        return preview;
    }

    const std::uint64_t sampleStride = std::max<std::uint64_t>(
        1,
        totalSteps / static_cast<std::uint64_t>(std::max<std::size_t>(1, sampleCount)));

    preview.burnPathKm.push_back(state.positionKm);
    std::uint64_t executedSteps = 0;
    while (sequence.status() == TransferBurnSequence::Status::Running) {
        if (!sequence.advanceOneStep(previewRuntime, previewTank)) {
            break;
        }
        ++executedSteps;
        if (executedSteps < totalSteps
            && executedSteps % sampleStride == 0) {
            preview.burnPathKm.push_back(previewRuntime.state().positionKm);
        }
    }

    if (sequence.status() != TransferBurnSequence::Status::Completed
        || executedSteps != totalSteps) {
        return TransferTrajectoryPreview{};
    }

    preview.finalState = previewRuntime.state();
    preview.burnPathKm.push_back(preview.finalState.positionKm);
    preview.finalOrbitPathKm = sampleOrbitalPath(preview.finalState, sampleCount);
    if (preview.finalOrbitPathKm.empty()) {
        return TransferTrajectoryPreview{};
    }

    preview.finalElements = calculateOrbitalElements(preview.finalState);
    preview.valid = true;
    return preview;
}

} // namespace orbit::core
