#pragma once

#include "OrbitalElements.h"
#include "OrbitalSimulation.h"
#include "PropellantTank.h"
#include "PrototypeNavigation.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace orbit::core {

// Samples a closed, bound two-body orbit for presentation. The returned points
// are positions in kilometres and do not modify orbital state. Non-bound or
// invalid states return an empty path.
[[nodiscard]] std::vector<Vector2> sampleOrbitalPath(
    const OrbitalState &state,
    std::size_t sampleCount = 128
) noexcept;

// Presentation preview of an explicit prototype transfer plan. The preview
// simulates a private copy of the state, tank, and burn sequence; it never
// mutates the active flight. It contains the burn arc and the resulting bound
// orbit path so QML can show where the selected plan leads.
struct TransferTrajectoryPreview final {
    bool valid = false;
    std::vector<Vector2> burnPathKm;
    std::vector<Vector2> finalOrbitPathKm;
    OrbitalState finalState{};
    std::optional<OrbitalElements> finalElements;
};

[[nodiscard]] TransferTrajectoryPreview buildPrototypeTransferPreview(
    const OrbitalState &state,
    const PropellantTank &tank,
    double fixedStepSeconds,
    const PrototypeTransferPlan &plan,
    std::size_t sampleCount = 64
) noexcept;

} // namespace orbit::core
