#pragma once

#include <optional>

namespace orbit::core {

// Converts a physical transfer duration into a player-facing real-time
// duration. It is deliberately separate from the orbital integrator:
// the integrator remains fixed-step while the application chooses how much
// simulated time to advance during each wall-clock second.
struct TransferPacingSettings final {
    static constexpr double DefaultMinimumRealSeconds = 5.0;
    static constexpr double DefaultMaximumRealSeconds = 120.0;
    static constexpr double DefaultReferenceTransferSeconds = 86400.0;
    static constexpr double HardMaximumRealSeconds = 120.0;

    double minimumRealSeconds = DefaultMinimumRealSeconds;
    double maximumRealSeconds = DefaultMaximumRealSeconds;
    double referenceTransferSeconds = DefaultReferenceTransferSeconds;

    [[nodiscard]] bool isValid() const noexcept;
};

struct TransferPacingResult final {
    double realDurationSeconds = 0.0;
    double simulationSecondsPerRealSecond = 0.0;
};

// Longer physical transfers take longer in real time, with a smooth
// diminishing-returns curve that approaches the configured maximum.
// The default maximum is two minutes. Player settings may lower the cap,
// but cannot raise it above the hard maximum.
[[nodiscard]] std::optional<TransferPacingResult> calculateTransferPacing(
    double transferSimulationSeconds,
    const TransferPacingSettings &settings = {}
) noexcept;

} // namespace orbit::core
