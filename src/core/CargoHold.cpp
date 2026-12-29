#include "CargoHold.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace orbit::core {

namespace {
constexpr double CapacityToleranceKg = 1e-12;

[[nodiscard]] std::size_t materialIndex(CargoMaterial material) noexcept
{
    return static_cast<std::size_t>(material);
}
} // namespace

bool isValidCargoMaterial(CargoMaterial material) noexcept
{
    switch (material) {
    case CargoMaterial::ScrapMetal:
    case CargoMaterial::Electronics:
    case CargoMaterial::OrdinaryMetal:
    case CargoMaterial::MetalSheeting:
    case CargoMaterial::Cables:
    case CargoMaterial::Insulation:
        return true;
    default:
        return false;
    }
}

std::string_view cargoMaterialName(CargoMaterial material) noexcept
{
    switch (material) {
    case CargoMaterial::ScrapMetal:
        return "Scrap Metal";
    case CargoMaterial::Electronics:
        return "Electronics";
    case CargoMaterial::OrdinaryMetal:
        return "Ordinary Metal";
    case CargoMaterial::MetalSheeting:
        return "Metal Sheeting";
    case CargoMaterial::Cables:
        return "Cables";
    case CargoMaterial::Insulation:
        return "Insulation";
    default:
        return "Unknown";
    }
}

CargoHold::CargoHold(double capacityKg) noexcept
    : capacityKg_(std::isfinite(capacityKg) && capacityKg > 0.0
              ? capacityKg
              : 0.0)
{
}

bool CargoHold::isValid() const noexcept
{
    return std::isfinite(capacityKg_) && capacityKg_ > 0.0;
}

double CargoHold::capacityKg() const noexcept
{
    return capacityKg_;
}

double CargoHold::totalMassKg() const noexcept
{
    return materialMassKg_ + components_.totalMassKg();
}

double CargoHold::remainingCapacityKg() const noexcept
{
    if (!isValid()) {
        return 0.0;
    }
    return std::max(0.0, capacityKg_ - totalMassKg());
}

bool CargoHold::canFit(double massKg) const noexcept
{
    return isValid()
        && std::isfinite(massKg)
        && massKg > 0.0
        && totalMassKg() + massKg <= capacityKg_ + CapacityToleranceKg;
}

bool CargoHold::addMaterial(CargoMaterial material, double massKg)
{
    if (!isValid() || !isValidCargoMaterial(material)
        || !std::isfinite(massKg) || massKg <= 0.0
        || !canFit(massKg)) {
        return false;
    }

    const std::size_t index = materialIndex(material);
    materialMasses_[index] += massKg;
    materialMassKg_ += massKg;
    return true;
}

bool CargoHold::removeMaterial(CargoMaterial material, double massKg)
{
    if (!isValid() || !isValidCargoMaterial(material)
        || !std::isfinite(massKg) || massKg <= 0.0) {
        return false;
    }

    const std::size_t index = materialIndex(material);
    if (materialMasses_[index] + CapacityToleranceKg < massKg) {
        return false;
    }
    materialMasses_[index] = std::max(0.0, materialMasses_[index] - massKg);
    materialMassKg_ = std::max(0.0, materialMassKg_ - massKg);
    return true;
}

bool CargoHold::addComponent(const ComponentState &component)
{
    if (!isValid() || !component.isValid()
        || !std::isfinite(component.massKg) || component.massKg <= 0.0
        || !canFit(component.massKg)) {
        return false;
    }

    return components_.add(component);
}

double CargoHold::materialMassKg(CargoMaterial material) const noexcept
{
    if (!isValidCargoMaterial(material)) {
        return 0.0;
    }
    return materialMasses_[materialIndex(material)];
}

double CargoHold::materialMassKg() const noexcept
{
    return materialMassKg_;
}

std::vector<CargoMaterialEntry> CargoHold::materials() const
{
    std::vector<CargoMaterialEntry> entries;
    constexpr std::array<CargoMaterial, CargoMaterialCount> orderedMaterials{{
        CargoMaterial::ScrapMetal,
        CargoMaterial::Electronics,
        CargoMaterial::OrdinaryMetal,
        CargoMaterial::MetalSheeting,
        CargoMaterial::Cables,
        CargoMaterial::Insulation,
    }};
    for (const CargoMaterial material : orderedMaterials) {
        const double massKg = materialMassKg(material);
        if (massKg > 0.0) {
            entries.push_back(CargoMaterialEntry{material, massKg});
        }
    }
    return entries;
}

const ComponentInventory &CargoHold::components() const noexcept
{
    return components_;
}

double CargoHold::componentMassKg() const noexcept
{
    return components_.totalMassKg();
}

void CargoHold::clear() noexcept
{
    materialMassKg_ = 0.0;
    materialMasses_.fill(0.0);
    components_.clear();
}

} // namespace orbit::core
