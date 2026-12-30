#pragma once

#include "CargoHold.h"
#include "Component.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace orbit::core {

// Typed slot kinds defined by frame recipes (DESIGN.md D-091, D-104).
enum class SlotType {
    Propulsion,
    Fuel,
    Computing,
    Power,
    Utility,
    Connection,
    Protection
};

inline constexpr std::size_t StarterFrameSlotCount = 8;

[[nodiscard]] std::optional<SlotType> slotTypeForFamily(ComponentFamily family) noexcept;
[[nodiscard]] bool isSlotCompatible(ComponentFamily family, SlotType slot) noexcept;
[[nodiscard]] std::string_view slotTypeName(SlotType slot) noexcept;

// Two material variants of the starter frame (D-113, D-115).
enum class FrameVariant {
    StandardMetal,
    ScrapMix
};

[[nodiscard]] std::string_view frameVariantName(FrameVariant variant) noexcept;
// The scrap mix has both a lower maximum condition and a higher condition
// loss per impact than the standard metal variant.
[[nodiscard]] double frameMaxCondition(FrameVariant variant) noexcept;
[[nodiscard]] double frameImpactDamageMultiplier(FrameVariant variant) noexcept;

struct MaterialCost final {
    CargoMaterial material = CargoMaterial::ScrapMetal;
    double massKg = 0.0;
};

// Fixed starter-frame slot layout (D-104): 1 propulsion, 1 fuel, 1 computing,
// 2 power, 1 utility, 1 connection, and 1 protection.
[[nodiscard]] const std::array<SlotType, StarterFrameSlotCount> &
starterFrameSlots() noexcept;

// Provisional construction recipe for the starter frame material variants
// (D-114: realistic provisional amounts, not final).
[[nodiscard]] std::vector<MaterialCost> starterFrameRecipe(FrameVariant variant);

// Provisional recipe for a spare replacement PDU. Used when the fixed PDU
// fitting is destroyed and must be replaced (D-127 follow-up). Not final.
[[nodiscard]] std::vector<MaterialCost> sparePduRecipe();

// Provisional preparation kit (D-109, D-125): a base kit plus an extra charge
// for each filled slot. Not final.
[[nodiscard]] std::vector<MaterialCost> preparationKit(std::size_t filledSlotCount);

// Definition of one first-version catalogue part. Every number is a
// provisional Milestone C placeholder (D-111, D-125), not final balance.
struct ComponentDefinition final {
    std::string_view definitionId;
    std::string_view displayName;
    ComponentFamily family = ComponentFamily::Cpu;
    SlotType slotType = SlotType::Computing;
    double massKg = 1.0;
    double quality = 0.5;
    std::string_view rarityId;
    std::string_view roleStatName;
    double roleStatValue = 0.0;
    double powerDrawWatts = 0.0;
    std::vector<CargoMaterial> repairMaterials;
    double repairKgPerFullCondition = 5.0;
};

inline constexpr std::string_view StarterPduDefinitionId = "starter-pdu";

[[nodiscard]] std::span<const ComponentDefinition> componentCatalog() noexcept;
[[nodiscard]] const ComponentDefinition *findComponentDefinition(
    std::string_view definitionId) noexcept;
[[nodiscard]] const ComponentDefinition *findComponentDefinitionForFamily(
    ComponentFamily family) noexcept;

// Builds a fresh component instance from a catalogue definition at full
// condition and the definition's lowest (starter) quality.
[[nodiscard]] ComponentState makeStarterComponent(std::string_view definitionId) noexcept;

// Repair material rules (D-107): metal sheeting repairs the frame; scrap or
// ordinary metal repairs general components; loose cables repair installed
// cables; loose insulation repairs installed insulation.
[[nodiscard]] std::vector<CargoMaterial> repairMaterialsFor(
    ComponentFamily family) noexcept;
[[nodiscard]] double repairKgPerFullConditionFor(ComponentFamily family) noexcept;

} // namespace orbit::core
