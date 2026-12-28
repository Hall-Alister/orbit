#pragma once

#include <cstdint>

namespace orbit::core {

// Converts variable render-frame durations into bounded, fixed simulation steps.
// Simulation behaviour therefore does not depend directly on display refresh rate.
class SimulationClock final {
public:
    static constexpr double DefaultFixedStepSeconds = 1.0 / 120.0;
    static constexpr double DefaultMaximumFrameSeconds = 0.25;
    static constexpr std::uint32_t DefaultMaximumStepsPerFrame = 8;

    explicit SimulationClock(
        double fixedStepSeconds = DefaultFixedStepSeconds,
        double maximumFrameSeconds = DefaultMaximumFrameSeconds,
        std::uint32_t maximumStepsPerFrame = DefaultMaximumStepsPerFrame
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
