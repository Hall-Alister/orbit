#include "SatelliteAssembly.h"

namespace orbit::core {

bool SatelliteAssembly::install(const ComponentState &component)
{
    return installed_.add(component);
}

std::optional<ComponentState> SatelliteAssembly::uninstallAt(std::size_t index)
{
    return installed_.removeAt(index);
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
