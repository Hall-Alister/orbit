#pragma once

#include "ComponentInventory.h"

#include <cstddef>
#include <optional>

namespace orbit::core {

// Owns the physical component instances currently installed on one satellite.
// This is an ownership boundary, not a completed construction ruleset:
// there are no slots, compatibility checks, recipes, or required-part rules.
class SatelliteAssembly final {
public:
    // Installs one valid physical component instance.
    // Identical component definitions may be installed more than once.
    [[nodiscard]] bool install(const ComponentState &component);

    // Removes an installed component and returns it to the caller.
    [[nodiscard]] std::optional<ComponentState> uninstallAt(std::size_t index);

    [[nodiscard]] const ComponentInventory &installedComponents() const noexcept;
    [[nodiscard]] std::size_t installedCount() const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] double installedMassKg() const noexcept;
    [[nodiscard]] std::size_t count(ComponentFamily family) const noexcept;

    void clear() noexcept;

private:
    ComponentInventory installed_;
};

} // namespace orbit::core
