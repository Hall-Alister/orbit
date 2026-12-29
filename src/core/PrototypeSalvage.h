#pragma once

#include "SalvageField.h"

namespace orbit::core {

// Prototype-only salvage parameters for the first salvage slice. These values
// are clearly labelled engineering placeholders, not final capture geometry,
// cargo limits, yields, or balance.
struct PrototypeSalvageSettings final {
    double captureRadiusKm = 400.0;
    double cargoCapacityKg = 20.0;

    [[nodiscard]] bool isValid() const noexcept;
};

// Large prototype objects use a fixed three-pass placeholder recovery count.
inline constexpr int PrototypeLargeDebrisPassCount = 3;

// Builds the small deterministic prototype debris field used by the playable
// slice. It contains small and large objects, raw-material yields, and a few
// component instances. Values and positions are engineering placeholders.
[[nodiscard]] SalvageField buildPrototypeSalvageField();

} // namespace orbit::core
