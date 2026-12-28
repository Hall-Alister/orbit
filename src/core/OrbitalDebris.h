#pragma once

#include "OrbitalSimulation.h"

#include <cstdint>
#include <vector>

namespace orbit::core {

// A debris object has only an identity and an Earth-centred orbital state.
// Salvage value, dimensions, capture rules, and component contents belong to
// later gameplay systems and are intentionally not inferred here.
struct OrbitalDebris final {
    std::uint64_t id = 0;
    OrbitalState state{};
};

class OrbitalDebrisField final {
public:
    explicit OrbitalDebrisField(
        OrbitalSimulation simulation = OrbitalSimulation{}
    ) noexcept;

    // IDs are caller-owned and must be unique within this field.
    [[nodiscard]] bool add(OrbitalDebris debris);
    [[nodiscard]] bool remove(std::uint64_t id) noexcept;

    // Advances every debris object under the same gravity model. The update
    // is transactional: if any object cannot advance, no object is changed.
    [[nodiscard]] bool advance(double deltaSeconds);

    // Writes matching IDs in field insertion order. Returns false for an
    // invalid query and leaves the output vector unchanged.
    [[nodiscard]] bool findWithinDistance(
        Vector2 positionKm,
        double radiusKm,
        std::vector<std::uint64_t> &matchingIds
    ) const;

    [[nodiscard]] const std::vector<OrbitalDebris> &items() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;

private:
    [[nodiscard]] static bool isUsable(const OrbitalDebris &debris) noexcept;

    OrbitalSimulation simulation_;
    std::vector<OrbitalDebris> items_;
};

} // namespace orbit::core
