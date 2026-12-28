#include "ComponentInventory.h"

#include <cmath>

namespace orbit::core {

bool ComponentInventory::add(const ComponentState &component)
{
    if (!component.isValid()) {
        return false;
    }

    const double nextMassKg = totalMassKg_ + component.massKg;
    if (!std::isfinite(nextMassKg)) {
        return false;
    }

    components_.push_back(component);
    totalMassKg_ = nextMassKg;
    return true;
}

std::optional<ComponentState> ComponentInventory::removeAt(std::size_t index)
{
    if (index >= components_.size()) {
        return std::nullopt;
    }

    ComponentState removed = components_[index];
    totalMassKg_ -= removed.massKg;
    components_.erase(components_.begin() + static_cast<std::ptrdiff_t>(index));
    return removed;
}

const std::vector<ComponentState> &ComponentInventory::components() const noexcept
{
    return components_;
}

std::size_t ComponentInventory::size() const noexcept
{
    return components_.size();
}

bool ComponentInventory::empty() const noexcept
{
    return components_.empty();
}

double ComponentInventory::totalMassKg() const noexcept
{
    return totalMassKg_;
}

void ComponentInventory::clear() noexcept
{
    components_.clear();
    totalMassKg_ = 0.0;
}

} // namespace orbit::core
