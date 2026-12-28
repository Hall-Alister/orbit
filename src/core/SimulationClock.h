#pragma once

#include <cstdint>

namespace orbit::core {

// Converts variable render-frame durations into bounded, fixed simulation steps.
// Simulation behaviour therefore does not depend directly on display refresh rate.
class SimulationClock final {
public:
    explicit SimulationClock(
        double fixedStepSeconds = 1.0 / 120.0,
        double maximumFrameSeconds = 0.25,
        std::uint32_t maximumStepsPerFrame = 8
    ) noexcept;

    // Returns the number of fixed steps available for this rendered frame.
    // Excess backlog is discarded after the per-frame step limit is reached.
    [[nodiscard]] std::uint32_t advance(double frameDeltaSeconds) noexcept;

    void reset() noexcept;

    [[nodiscard]] double fixedStepSeconds() const noexcept;
    [[nodiscard]] double interpolationAlpha() const noexcept;
    [[nodiscard]] double simulatedSeconds() const noexcept;
    [[nodiscard]] std::uint64_t totalSteps() const noexcept;

private:
    double fixedStepSeconds_;
    double maximumFrameSeconds_;
    std::uint32_t maximumStepsPerFrame_;
    double accumulator_ = 0.0;
    double simulatedSeconds_ = 0.0;
    std::uint64_t totalSteps_ = 0;
};

} // namespace orbit::core
