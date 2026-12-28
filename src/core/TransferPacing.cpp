#include "TransferPacing.h"

#include <algorithm>
#include <cmath>

namespace orbit::core {

bool TransferPacingSettings::isValid() const noexcept
{
    return std::isfinite(minimumRealSeconds)
        && std::isfinite(maximumRealSeconds)
        && std::isfinite(referenceTransferSeconds)
        && minimumRealSeconds >= 1.0
        && maximumRealSeconds >= minimumRealSeconds
        && maximumRealSeconds <= HardMaximumRealSeconds
        && referenceTransferSeconds > 0.0;
}

std::optional<TransferPacingResult> calculateTransferPacing(
    double transferSimulationSeconds,
    const TransferPacingSettings &settings
) noexcept
{
    if (!std::isfinite(transferSimulationSeconds)
        || transferSimulationSeconds <= 0.0
        || !settings.isValid()) {
        return std::nullopt;
    }

    // Evaluate x / (x + reference) without overflowing when x is very large.
    const double fraction = transferSimulationSeconds >= settings.referenceTransferSeconds
        ? 1.0 / (1.0 + settings.referenceTransferSeconds / transferSimulationSeconds)
        : transferSimulationSeconds
            / (settings.referenceTransferSeconds + transferSimulationSeconds);

    const double realDurationSeconds = std::clamp(
        settings.minimumRealSeconds
            + fraction * (settings.maximumRealSeconds - settings.minimumRealSeconds),
        settings.minimumRealSeconds,
        settings.maximumRealSeconds
    );

    const double simulationRate =
        transferSimulationSeconds / realDurationSeconds;

    if (!std::isfinite(realDurationSeconds)
        || !std::isfinite(simulationRate)
        || realDurationSeconds <= 0.0
        || simulationRate <= 0.0) {
        return std::nullopt;
    }

    return TransferPacingResult{realDurationSeconds, simulationRate};
}

} // namespace orbit::core
