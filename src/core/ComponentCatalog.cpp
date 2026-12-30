#include "ComponentCatalog.h"

namespace orbit::core {

namespace {

// Provisional Milestone C tuning values. These are realistic placeholders,
// not final balance (D-111, D-113, D-114, D-115, D-125).
constexpr double ScrapMixMaxCondition = 0.80;
constexpr double StandardMetalMaxCondition = 1.0;
constexpr double ScrapMixImpactDamageMultiplier = 1.25;
constexpr double StandardMetalImpactDamageMultiplier = 1.0;

// Frame recipe amounts (provisional).
constexpr double StandardFrameOrdinaryMetalKg = 30.0;
constexpr double ScrapFrameScrapMetalKg = 22.0;
constexpr double ScrapFrameOrdinaryMetalKg = 10.0;

// Spare PDU recipe (provisional).
constexpr double SparePduOrdinaryMetalKg = 4.0;
constexpr double SparePduElectronicsKg = 1.0;

// Preparation kit (provisional): base goods plus an extra charge per filled
// slot (D-109). Values are tuned so one coasting-flight salvage haul (about
// 6 kg scrap and 2.5 kg electronics in the prototype field) covers the kit;
// the earlier 4 + 1 kg per slot exhausted scrap after five flights and
// deadlocked the prototype loop. Not final balance.
constexpr double PreparationBaseScrapMetalKg = 1.0;
constexpr double PreparationBaseElectronicsKg = 1.0;
constexpr double PreparationScrapMetalPerFilledSlotKg = 0.5;

// Provisional repair cost per full condition point.
constexpr double FrameRepairKgPerFullCondition = 12.0;
constexpr double GeneralRepairKgPerFullCondition = 5.0;
constexpr double ConnectionRepairKgPerFullCondition = 1.5;

const std::array<ComponentDefinition, 9> &catalogStorage()
{
    static const std::array<ComponentDefinition, 9> catalog{{
        {
            "starter-thruster",
            "Starter Thruster",
            ComponentFamily::Thruster,
            SlotType::Propulsion,
            14.0,
            0.5,
            "common",
            "Thrust",
            4500.0,
            0.0,
            {CargoMaterial::OrdinaryMetal, CargoMaterial::ScrapMetal},
            GeneralRepairKgPerFullCondition,
        },
        {
            "starter-fuel-tank",
            "Starter Fuel Tank",
            ComponentFamily::FuelTank,
            SlotType::Fuel,
            8.0,
            0.5,
            "common",
            "Propellant capacity (kg)",
            20.0,
            0.0,
            {CargoMaterial::OrdinaryMetal, CargoMaterial::ScrapMetal},
            GeneralRepairKgPerFullCondition,
        },
        {
            "starter-cpu",
            "Starter CPU",
            ComponentFamily::Cpu,
            SlotType::Computing,
            3.0,
            0.5,
            "common",
            "Processing",
            1.0,
            15.0,
            {CargoMaterial::OrdinaryMetal, CargoMaterial::ScrapMetal},
            GeneralRepairKgPerFullCondition,
        },
        {
            "starter-solar-panel",
            "Starter Solar Panel",
            ComponentFamily::SolarPanel,
            SlotType::Power,
            5.0,
            0.5,
            "common",
            "Power output (W)",
            160.0,
            0.0,
            {CargoMaterial::OrdinaryMetal, CargoMaterial::ScrapMetal},
            GeneralRepairKgPerFullCondition,
        },
        {
            "starter-battery",
            "Starter Battery",
            ComponentFamily::Battery,
            SlotType::Power,
            6.0,
            0.5,
            "common",
            "Energy storage (kWh)",
            0.6,
            0.0,
            {CargoMaterial::OrdinaryMetal, CargoMaterial::ScrapMetal},
            GeneralRepairKgPerFullCondition,
        },
        {
            "starter-scoop",
            "Starter Collection Scoop",
            ComponentFamily::CollectionScoop,
            SlotType::Utility,
            6.0,
            0.5,
            "common",
            "Capture radius (km)",
            400.0,
            5.0,
            {CargoMaterial::OrdinaryMetal, CargoMaterial::ScrapMetal},
            GeneralRepairKgPerFullCondition,
        },
        {
            "starter-cables",
            "Starter Cables",
            ComponentFamily::Cables,
            SlotType::Connection,
            1.5,
            0.5,
            "common",
            "Conductance",
            1.0,
            0.0,
            {CargoMaterial::Cables},
            ConnectionRepairKgPerFullCondition,
        },
        {
            "starter-insulation",
            "Starter Insulation",
            ComponentFamily::Insulation,
            SlotType::Protection,
            2.0,
            0.5,
            "common",
            "Protection",
            1.0,
            0.0,
            {CargoMaterial::Insulation},
            ConnectionRepairKgPerFullCondition,
        },
        {
            // Fixed fitting of the starter frame (D-108). It does not use a slot.
            "starter-pdu",
            "Fixed Power Distribution Unit",
            ComponentFamily::Pdu,
            SlotType::Power,
            2.0,
            0.5,
            "common",
            "Distribution",
            1.0,
            2.0,
            {CargoMaterial::OrdinaryMetal, CargoMaterial::ScrapMetal},
            GeneralRepairKgPerFullCondition,
        },
    }};
    return catalog;
}

} // namespace

std::optional<SlotType> slotTypeForFamily(ComponentFamily family) noexcept
{
    switch (family) {
    case ComponentFamily::Thruster:
        return SlotType::Propulsion;
    case ComponentFamily::FuelTank:
        return SlotType::Fuel;
    case ComponentFamily::Cpu:
        return SlotType::Computing;
    case ComponentFamily::SolarPanel:
    case ComponentFamily::Battery:
        return SlotType::Power;
    case ComponentFamily::CollectionScoop:
        return SlotType::Utility;
    case ComponentFamily::Cables:
        return SlotType::Connection;
    case ComponentFamily::Insulation:
        return SlotType::Protection;
    case ComponentFamily::Frame:
    case ComponentFamily::Pdu:
    default:
        return std::nullopt;
    }
}

bool isSlotCompatible(ComponentFamily family, SlotType slot) noexcept
{
    const auto required = slotTypeForFamily(family);
    return required.has_value() && *required == slot;
}

std::string_view slotTypeName(SlotType slot) noexcept
{
    switch (slot) {
    case SlotType::Propulsion:
        return "Propulsion";
    case SlotType::Fuel:
        return "Fuel";
    case SlotType::Computing:
        return "Computing";
    case SlotType::Power:
        return "Power";
    case SlotType::Utility:
        return "Utility";
    case SlotType::Connection:
        return "Connection";
    case SlotType::Protection:
        return "Protection";
    default:
        return "Unknown";
    }
}

std::string_view frameVariantName(FrameVariant variant) noexcept
{
    switch (variant) {
    case FrameVariant::StandardMetal:
        return "Standard metal";
    case FrameVariant::ScrapMix:
        return "Scrap mix";
    default:
        return "Unknown";
    }
}

double frameMaxCondition(FrameVariant variant) noexcept
{
    return variant == FrameVariant::ScrapMix
        ? ScrapMixMaxCondition
        : StandardMetalMaxCondition;
}

double frameImpactDamageMultiplier(FrameVariant variant) noexcept
{
    return variant == FrameVariant::ScrapMix
        ? ScrapMixImpactDamageMultiplier
        : StandardMetalImpactDamageMultiplier;
}

const std::array<SlotType, StarterFrameSlotCount> &starterFrameSlots() noexcept
{
    static const std::array<SlotType, StarterFrameSlotCount> slots{{
        SlotType::Propulsion,
        SlotType::Fuel,
        SlotType::Computing,
        SlotType::Power,
        SlotType::Power,
        SlotType::Utility,
        SlotType::Connection,
        SlotType::Protection,
    }};
    return slots;
}

std::vector<MaterialCost> starterFrameRecipe(FrameVariant variant)
{
    if (variant == FrameVariant::ScrapMix) {
        return {
            {CargoMaterial::ScrapMetal, ScrapFrameScrapMetalKg},
            {CargoMaterial::OrdinaryMetal, ScrapFrameOrdinaryMetalKg},
        };
    }
    return {
        {CargoMaterial::OrdinaryMetal, StandardFrameOrdinaryMetalKg},
    };
}

std::vector<MaterialCost> sparePduRecipe()
{
    return {
        {CargoMaterial::OrdinaryMetal, SparePduOrdinaryMetalKg},
        {CargoMaterial::Electronics, SparePduElectronicsKg},
    };
}

std::vector<MaterialCost> preparationKit(std::size_t filledSlotCount)
{
    return {
        {CargoMaterial::ScrapMetal,
         PreparationBaseScrapMetalKg
             + PreparationScrapMetalPerFilledSlotKg
                 * static_cast<double>(filledSlotCount)},
        {CargoMaterial::Electronics, PreparationBaseElectronicsKg},
    };
}

std::span<const ComponentDefinition> componentCatalog() noexcept
{
    return catalogStorage();
}

const ComponentDefinition *findComponentDefinition(
    std::string_view definitionId) noexcept
{
    for (const ComponentDefinition &definition : catalogStorage()) {
        if (definition.definitionId == definitionId) {
            return &definition;
        }
    }
    return nullptr;
}

const ComponentDefinition *findComponentDefinitionForFamily(
    ComponentFamily family) noexcept
{
    for (const ComponentDefinition &definition : catalogStorage()) {
        if (definition.family == family) {
            return &definition;
        }
    }
    return nullptr;
}

ComponentState makeStarterComponent(std::string_view definitionId) noexcept
{
    const ComponentDefinition *definition = findComponentDefinition(definitionId);
    if (definition == nullptr) {
        return {};
    }
    return ComponentState{
        std::string(definition->definitionId),
        definition->family,
        std::string(definition->rarityId),
        definition->quality,
        1.0,
        definition->massKg,
    };
}

std::vector<CargoMaterial> repairMaterialsFor(ComponentFamily family) noexcept
{
    switch (family) {
    case ComponentFamily::Frame:
        return {CargoMaterial::MetalSheeting};
    case ComponentFamily::Cables:
        return {CargoMaterial::Cables};
    case ComponentFamily::Insulation:
        return {CargoMaterial::Insulation};
    default:
        return {CargoMaterial::OrdinaryMetal, CargoMaterial::ScrapMetal};
    }
}

double repairKgPerFullConditionFor(ComponentFamily family) noexcept
{
    switch (family) {
    case ComponentFamily::Frame:
        return FrameRepairKgPerFullCondition;
    case ComponentFamily::Cables:
    case ComponentFamily::Insulation:
        return ConnectionRepairKgPerFullCondition;
    default:
        return GeneralRepairKgPerFullCondition;
    }
}

} // namespace orbit::core
