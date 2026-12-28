#pragma once

#include "Component.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace orbit::core {

// A collection of physical component instances held by a satellite or
// station-side inventory. This layer deliberately has no capacity, slot,
// compatibility, crafting, or resource-conversion rules.
class ComponentInventory final {
public:
    // Adds one valid component instance. Identical definitions are allowed:
    // two recovered parts can be separate physical instances.
    [[nodiscard]] bool add(const ComponentState &component);

    // Removes and returns the component at the requested current index.
    // Returns no value when the index is outside the inventory.
    [[nodiscard]] std::optional<ComponentState> removeAt(std::size_t index);

    [[nodiscard]] const std::vector<ComponentState> &components() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] double totalMassKg() const noexcept;

    void clear() noexcept;

private:
    std::vector<ComponentState> components_;
    double totalMassKg_ = 0.0;
};

} // namespace orbit::core
