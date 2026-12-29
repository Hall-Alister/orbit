#pragma once

#include "ComponentInventory.h"

#include <array>
#include <cstddef>
#include <string_view>
#include <vector>

namespace orbit::core {

// Placeholder material identities for the first salvage slice. Material names
// and yields are not final campaign resources or balance values.
enum class CargoMaterial {
    ScrapMetal,
    Electronics
};

inline constexpr std::size_t CargoMaterialCount = 2;

[[nodiscard]] bool isValidCargoMaterial(CargoMaterial material) noexcept;
[[nodiscard]] std::string_view cargoMaterialName(CargoMaterial material) noexcept;

struct CargoMaterialEntry final {
    CargoMaterial material = CargoMaterial::ScrapMetal;
    double massKg = 0.0;
};

// Holds the active satellite's recovered materials and component instances.
// Capacity is a caller-supplied mass limit in kilograms. Adding material or a
// component is atomic and fails when the new total would exceed capacity.
// Cargo belongs to the active satellite; this class does not secure, transfer,
// or persist cargo.
class CargoHold final {
public:
    explicit CargoHold(double capacityKg = 0.0) noexcept;

    [[nodiscard]] bool isValid() const noexcept;
    [[nodiscard]] double capacityKg() const noexcept;
    [[nodiscard]] double totalMassKg() const noexcept;
    [[nodiscard]] double remainingCapacityKg() const noexcept;

    [[nodiscard]] bool canFit(double massKg) const noexcept;
    [[nodiscard]] bool addMaterial(CargoMaterial material, double massKg);
    [[nodiscard]] bool addComponent(const ComponentState &component);

    [[nodiscard]] double materialMassKg(CargoMaterial material) const noexcept;
    [[nodiscard]] double materialMassKg() const noexcept;
    [[nodiscard]] std::vector<CargoMaterialEntry> materials() const;
    [[nodiscard]] const ComponentInventory &components() const noexcept;
    [[nodiscard]] double componentMassKg() const noexcept;

    void clear() noexcept;

private:
    double capacityKg_ = 0.0;
    double materialMassKg_ = 0.0;
    std::array<double, CargoMaterialCount> materialMasses_{};
    ComponentInventory components_;
};

} // namespace orbit::core
