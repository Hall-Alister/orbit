#pragma once

#include <string>

namespace orbit::core {

// Confirmed component families from DESIGN.md. This enum identifies a
// component's gameplay role; it does not define slots or compatibility.
enum class ComponentFamily {
    Cpu,
    Battery,
    SolarPanel,
    Insulation,
    Thruster,
    FuelTank,
    CollectionScoop
};

// Data for one installed or recovered component.
//
// quality and condition are separate: repair may change condition, but must
// not change inherent quality. condition is represented as a normalised
// fraction in [0, 1]. massKg is physical mass, not a balance score.
//
// rarityId and definitionId are opaque catalogue identifiers. No rarity
// tiers, component recipes, slot rules, or balance values are defined here.
struct ComponentState final {
    std::string definitionId;
    ComponentFamily family = ComponentFamily::Cpu;
    std::string rarityId;
    double quality = 1.0;
    double condition = 1.0;
    double massKg = 1.0;

    [[nodiscard]] bool isValid() const noexcept;
};

} // namespace orbit::core
