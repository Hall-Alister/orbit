#include "SatelliteAssembly.h"

namespace orbit::core {

bool SatelliteAssembly::install(const ComponentState &component)
{
    return installed_.add(component);
}

bool SatelliteAssembly::installFrom(ComponentInventory &source, std::size_t index)
{
    if (index >= source.size()) {
        return false;
    }

    const ComponentState component = source.components()[index];
    if (!installed_.add(component)) {
        return false;
    }

    // The index was checked and this method is the only mutator operating on
    // source during this synchronous transfer.
    if (!source.removeAt(index).has_value()) {
        (void)installed_.removeAt(installed_.size() - 1);
        return false;
    }

    return true;
}

std::optional<ComponentState> SatelliteAssembly::uninstallAt(std::size_t index)
{
    return installed_.removeAt(index);
}

bool SatelliteAssembly::uninstallTo(
    ComponentInventory &destination,
    std::size_t index)
{
    if (index >= installed_.size()) {
        return false;
    }

    const ComponentState component = installed_.components()[index];
    if (!destination.add(component)) {
        return false;
    }

    if (!installed_.removeAt(index).has_value()) {
        (void)destination.removeAt(destination.size() - 1);
        return false;
    }

    return true;
}

const ComponentInventory &SatelliteAssembly::installedComponents() const noexcept
{
    return installed_;
}

std::size_t SatelliteAssembly::installedCount() const noexcept
{
    return installed_.size();
}

bool SatelliteAssembly::empty() const noexcept
{
    return installed_.empty();
}

double SatelliteAssembly::installedMassKg() const noexcept
{
    return installed_.totalMassKg();
}

std::size_t SatelliteAssembly::count(ComponentFamily family) const noexcept
{
    std::size_t result = 0;
    for (const auto &component : installed_.components()) {
        if (component.family == family) {
            ++result;
        }
    }
    return result;
}

void SatelliteAssembly::clear() noexcept
{
    installed_.clear();
}

} // namespace orbit::core
