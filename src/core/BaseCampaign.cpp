#include "BaseCampaign.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <istream>
#include <ostream>
#include <sstream>
#include <utility>

namespace orbit::core {

namespace {

constexpr double ComparisonTolerance = 1e-12;

[[nodiscard]] bool isUsableAmount(double massKg) noexcept
{
    return std::isfinite(massKg) && massKg > 0.0;
}

[[nodiscard]] double repairStockMassKg(
    const std::vector<CargoMaterial> &materials,
    const BaseStorage &storage
) noexcept
{
    double total = 0.0;
    for (const CargoMaterial material : materials) {
        total += storage.materialMassKg(material);
    }
    return total;
}

[[nodiscard]] bool hasRepairStock(
    const BaseStorage &storage,
    const std::vector<CargoMaterial> &materials,
    double kg
) noexcept
{
    return isUsableAmount(kg)
        && repairStockMassKg(materials, storage) + ComparisonTolerance >= kg;
}

void consumeRepairStock(
    BaseStorage &storage,
    const std::vector<CargoMaterial> &materials,
    double kg
) noexcept
{
    double remaining = kg;
    for (const CargoMaterial material : materials) {
        if (remaining <= ComparisonTolerance) {
            break;
        }
        const double available = storage.materialMassKg(material);
        const double take = std::min(available, remaining);
        if (take > 0.0) {
            (void)storage.removeMaterial(material, take);
            remaining -= take;
        }
    }
}

[[nodiscard]] double repairStockMassKg(
    const std::vector<CargoMaterial> &materials,
    const CargoHold &cargo
) noexcept
{
    double total = 0.0;
    for (const CargoMaterial material : materials) {
        total += cargo.materialMassKg(material);
    }
    return total;
}

[[nodiscard]] bool hasRepairStock(
    const CargoHold &cargo,
    const std::vector<CargoMaterial> &materials,
    double kg
) noexcept
{
    return isUsableAmount(kg)
        && repairStockMassKg(materials, cargo) + ComparisonTolerance >= kg;
}

void consumeRepairStock(
    CargoHold &cargo,
    const std::vector<CargoMaterial> &materials,
    double kg
) noexcept
{
    double remaining = kg;
    for (const CargoMaterial material : materials) {
        if (remaining <= ComparisonTolerance) {
            break;
        }
        const double available = cargo.materialMassKg(material);
        const double take = std::min(available, remaining);
        if (take > 0.0) {
            (void)cargo.removeMaterial(material, take);
            remaining -= take;
        }
    }
}

struct RepairCost final {
    double gain = 0.0;
    double costKg = 0.0;
    std::vector<CargoMaterial> materials;
};

[[nodiscard]] RepairCost computeRepairCost(
    ComponentFamily family,
    double currentCondition,
    double maximumCondition,
    RepairSize size)
{
    RepairCost cost;
    cost.materials = repairMaterialsFor(family);
    const double requested = repairConditionGain(size);
    const double newCondition =
        std::min(maximumCondition, currentCondition + requested);
    cost.gain = std::max(0.0, newCondition - currentCondition);
    cost.costKg = cost.gain * repairKgPerFullConditionFor(family);
    return cost;
}

[[nodiscard]] RepairQuote makeRepairQuote(
    ComponentFamily family,
    double currentCondition,
    double maximumCondition,
    RepairSize size,
    const BaseStorage &storage)
{
    RepairQuote quote;
    quote.currentCondition = currentCondition;
    quote.maximumCondition = maximumCondition;
    quote.requestedGain = repairConditionGain(size);
    quote.haveKg = repairStockMassKg(repairMaterialsFor(family), storage);
    if (!(currentCondition > 0.0)) {
        quote.materials = repairMaterialsFor(family);
        quote.status = RepairQuoteStatus::Destroyed;
        return quote;
    }
    if (currentCondition >= maximumCondition - ComparisonTolerance) {
        quote.materials = repairMaterialsFor(family);
        quote.status = RepairQuoteStatus::AtMaximum;
        return quote;
    }
    const RepairCost cost =
        computeRepairCost(family, currentCondition, maximumCondition, size);
    quote.materials = cost.materials;
    quote.gain = cost.gain;
    quote.costKg = cost.costKg;
    quote.status = RepairQuoteStatus::Ready;
    return quote;
}

void setError(std::string *error, std::string_view message)
{
    if (error != nullptr) {
        *error = message;
    }
}

void writeComponent(std::ostream &out, const ComponentState &component)
{
    out << std::quoted(component.definitionId) << ' '
        << static_cast<int>(component.family) << ' '
        << std::quoted(component.rarityId) << ' '
        << component.quality << ' '
        << component.condition << ' '
        << component.massKg;
}

[[nodiscard]] bool readComponent(std::istream &in, ComponentState &component)
{
    int family = 0;
    if (!(in >> std::quoted(component.definitionId)
              >> family
              >> std::quoted(component.rarityId)
              >> component.quality
              >> component.condition
              >> component.massKg)) {
        return false;
    }
    component.family = static_cast<ComponentFamily>(family);
    return component.isValid();
}

} // namespace

// --- BaseStorage -----------------------------------------------------------

bool BaseStorage::addMaterial(CargoMaterial material, double massKg) noexcept
{
    if (!isValidCargoMaterial(material) || !isUsableAmount(massKg)) {
        return false;
    }
    materialMasses_[static_cast<std::size_t>(material)] += massKg;
    totalMaterialMassKg_ += massKg;
    return true;
}

bool BaseStorage::removeMaterial(CargoMaterial material, double massKg) noexcept
{
    if (!isValidCargoMaterial(material) || !isUsableAmount(massKg)) {
        return false;
    }
    const std::size_t index = static_cast<std::size_t>(material);
    if (materialMasses_[index] + ComparisonTolerance < massKg) {
        return false;
    }
    materialMasses_[index] = std::max(0.0, materialMasses_[index] - massKg);
    totalMaterialMassKg_ = std::max(0.0, totalMaterialMassKg_ - massKg);
    return true;
}

bool BaseStorage::hasMaterial(CargoMaterial material, double massKg) const noexcept
{
    return isValidCargoMaterial(material) && isUsableAmount(massKg)
        && materialMassKg(material) + ComparisonTolerance >= massKg;
}

double BaseStorage::materialMassKg(CargoMaterial material) const noexcept
{
    if (!isValidCargoMaterial(material)) {
        return 0.0;
    }
    return materialMasses_[static_cast<std::size_t>(material)];
}

double BaseStorage::totalMaterialMassKg() const noexcept
{
    return totalMaterialMassKg_;
}

std::vector<CargoMaterialEntry> BaseStorage::materials() const
{
    constexpr std::array<CargoMaterial, CargoMaterialCount> orderedMaterials{{
        CargoMaterial::ScrapMetal,
        CargoMaterial::Electronics,
        CargoMaterial::OrdinaryMetal,
        CargoMaterial::MetalSheeting,
        CargoMaterial::Cables,
        CargoMaterial::Insulation,
    }};
    std::vector<CargoMaterialEntry> entries;
    for (const CargoMaterial material : orderedMaterials) {
        const double massKg = materialMassKg(material);
        if (massKg > 0.0) {
            entries.push_back(CargoMaterialEntry{material, massKg});
        }
    }
    return entries;
}

bool BaseStorage::addComponent(const ComponentState &component)
{
    if (!component.isValid()) {
        return false;
    }
    return components_.add(component);
}

const ComponentInventory &BaseStorage::components() const noexcept
{
    return components_;
}

std::optional<ComponentState> BaseStorage::takeComponent(std::size_t index)
{
    return components_.removeAt(index);
}

void BaseStorage::clear() noexcept
{
    materialMasses_.fill(0.0);
    totalMaterialMassKg_ = 0.0;
    components_.clear();
}

// --- HangarSatellite -------------------------------------------------------

bool HangarSatellite::isLaunchReady() const noexcept
{
    if (!(frameCondition > 0.0) || !pdu.has_value() || !(pdu->condition > 0.0)) {
        return false;
    }
    return firstEmptySlot().has_value() == false;
}

std::size_t HangarSatellite::filledSlotCount() const noexcept
{
    std::size_t count = 0;
    for (const auto &slot : slots) {
        if (slot.has_value()) {
            ++count;
        }
    }
    return count;
}

double HangarSatellite::frameMaxCondition() const noexcept
{
    return orbit::core::frameMaxCondition(frameVariant);
}

double HangarSatellite::totalInstalledMassKg() const noexcept
{
    double total = 0.0;
    for (const auto &slot : slots) {
        if (slot.has_value()) {
            total += slot->massKg;
        }
    }
    if (pdu.has_value()) {
        total += pdu->massKg;
    }
    return total;
}

std::optional<std::size_t> HangarSatellite::firstEmptySlot() const noexcept
{
    for (std::size_t index = 0; index < slots.size(); ++index) {
        if (!slots[index].has_value()) {
            return index;
        }
    }
    return std::nullopt;
}

HangarSatellite createStarterSatellite(std::string id)
{
    HangarSatellite satellite = createEmptySatellite(
        FrameVariant::StandardMetal, std::move(id), "JANITOR-1");
    satellite.slots[0] = makeStarterComponent("starter-thruster");
    satellite.slots[1] = makeStarterComponent("starter-fuel-tank");
    satellite.slots[2] = makeStarterComponent("starter-cpu");
    satellite.slots[3] = makeStarterComponent("starter-solar-panel");
    satellite.slots[4] = makeStarterComponent("starter-battery");
    satellite.slots[5] = makeStarterComponent("starter-scoop");
    satellite.slots[6] = makeStarterComponent("starter-cables");
    satellite.slots[7] = makeStarterComponent("starter-insulation");
    return satellite;
}

HangarSatellite createEmptySatellite(
    FrameVariant variant,
    std::string id,
    std::string name)
{
    HangarSatellite satellite;
    satellite.id = std::move(id);
    satellite.name = std::move(name);
    satellite.frameVariant = variant;
    satellite.frameCondition = frameMaxCondition(variant);
    satellite.pdu = makeStarterComponent(StarterPduDefinitionId);
    return satellite;
}

bool isInsideStationRadius(
    Vector2 satellitePositionKm,
    Vector2 stationPositionKm,
    double radiusKm) noexcept
{
    if (!satellitePositionKm.isFinite() || !stationPositionKm.isFinite()
        || !std::isfinite(radiusKm) || radiusKm <= 0.0) {
        return false;
    }
    return std::hypot(
               satellitePositionKm.x - stationPositionKm.x,
               satellitePositionKm.y - stationPositionKm.y)
        <= radiusKm;
}

Vector2 prototypeStationPositionKm(double simulationSeconds) noexcept
{
    if (!std::isfinite(simulationSeconds)) {
        return {};
    }
    const double radius = provisional::StationOrbitRadiusKm;
    const double meanMotion = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2
        / (radius * radius * radius));
    const double angle = provisional::StationInitialAngleRadians
        + meanMotion * simulationSeconds;
    return {radius * std::cos(angle), radius * std::sin(angle)};
}

CollisionDamageSplit collisionDamageSplit(
    double relativeSpeedKmPerS,
    FrameVariant variant) noexcept
{
    if (!std::isfinite(relativeSpeedKmPerS) || relativeSpeedKmPerS <= 0.0) {
        return {};
    }
    const double ratio =
        relativeSpeedKmPerS / provisional::CollisionReferenceSpeedKmPerS;
    const double hit =
        provisional::CollisionDamageAtReferenceSpeed * ratio * ratio;
    if (!(hit > 0.0)) {
        return {};
    }
    CollisionDamageSplit split;
    split.frameLoss = hit * provisional::CollisionFrameShare
        * frameImpactDamageMultiplier(variant);
    split.installedPartsTotal =
        hit * provisional::CollisionInstalledPartsShare;
    return split;
}

double collisionConditionLoss(
    double relativeSpeedKmPerS,
    FrameVariant variant) noexcept
{
    return collisionDamageSplit(relativeSpeedKmPerS, variant).frameLoss;
}

int conditionWarningLevel(double condition) noexcept
{
    if (!std::isfinite(condition)) {
        return 0;
    }
    int level = 0;
    for (const double threshold : provisional::ConditionWarningThresholds) {
        if (condition <= threshold) {
            ++level;
        }
    }
    return level;
}

std::string_view conditionStatusLabel(double condition) noexcept
{
    if (!std::isfinite(condition) || condition < 0.0 || condition > 1.0) {
        return "UNKNOWN";
    }
    if (condition == 0.0) {
        return "DESTROYED";
    }
    switch (conditionWarningLevel(condition)) {
    case 0: return "OPERATIONAL";
    case 1: return "DAMAGED";
    case 2: return "SEVERELY DAMAGED";
    default: return "CRITICAL";
    }
}

bool allInstalledComponentsBelowFailureCondition(
    const HangarSatellite &satellite) noexcept
{
    const double threshold = provisional::ComponentFailureConditionThreshold;
    for (const auto &slot : satellite.slots) {
        if (slot.has_value() && !(slot->condition < threshold)) {
            return false;
        }
    }
    if (satellite.pdu.has_value() && !(satellite.pdu->condition < threshold)) {
        return false;
    }
    return true;
}

// --- BasePowerState --------------------------------------------------------

double BasePowerState::fraction() const noexcept
{
    if (!std::isfinite(chargeUnits) || provisional::BasePowerCapacityUnits <= 0.0) {
        return 0.0;
    }
    return std::clamp(
        chargeUnits / provisional::BasePowerCapacityUnits, 0.0, 1.0);
}

bool BasePowerState::isWarning() const noexcept
{
    return fraction() <= provisional::BasePowerWarningFraction;
}

bool BasePowerState::isDepleted() const noexcept
{
    return chargeUnits <= 0.0;
}

void BasePowerState::reset() noexcept
{
    chargeUnits = provisional::BasePowerCapacityUnits;
}

bool BasePowerState::advanceSimSeconds(double simulationSeconds) noexcept
{
    if (!std::isfinite(simulationSeconds) || simulationSeconds <= 0.0
        || !std::isfinite(chargeUnits)) {
        return false;
    }
    const double drain = provisional::BasePowerDrainUnitsPerSimHour
        * (simulationSeconds / 3600.0);
    if (!std::isfinite(drain) || drain <= 0.0) {
        return false;
    }
    chargeUnits = std::max(0.0, chargeUnits - drain);
    return true;
}

// --- BaseCampaign ----------------------------------------------------------

double repairConditionGain(RepairSize size) noexcept
{
    return size == RepairSize::Small
        ? provisional::SmallRepairConditionGain
        : provisional::LargeRepairConditionGain;
}

BaseCampaign::BaseCampaign()
{
    resetToStarterState();
}

void BaseCampaign::newRun()
{
    resetToStarterState();
}

void BaseCampaign::resetToStarterState()
{
    storage_.clear();
    // Provisional starting stock so the starter satellite can be prepared
    // and repaired from the start. Not final balance (D-125).
    (void)storage_.addMaterial(CargoMaterial::ScrapMetal, provisional::StarterScrapMetalKg);
    (void)storage_.addMaterial(CargoMaterial::OrdinaryMetal, provisional::StarterOrdinaryMetalKg);
    (void)storage_.addMaterial(CargoMaterial::MetalSheeting, provisional::StarterMetalSheetingKg);
    (void)storage_.addMaterial(CargoMaterial::Electronics, provisional::StarterElectronicsKg);
    (void)storage_.addMaterial(CargoMaterial::Cables, provisional::StarterCablesKg);
    (void)storage_.addMaterial(CargoMaterial::Insulation, provisional::StarterInsulationKg);
    hangar_.clear();
    hangar_.push_back(createStarterSatellite("sat-1"));
    activeSatelliteIndex_ = 0;
    basePower_.reset();
    lostSatellites_.clear();
    campaignTimeSeconds_ = 0.0;
    nextSatelliteNumber_ = 2;
}

BaseStorage &BaseCampaign::storage() noexcept
{
    return storage_;
}

const BaseStorage &BaseCampaign::storage() const noexcept
{
    return storage_;
}

std::vector<HangarSatellite> &BaseCampaign::hangar() noexcept
{
    return hangar_;
}

const std::vector<HangarSatellite> &BaseCampaign::hangar() const noexcept
{
    return hangar_;
}

std::size_t BaseCampaign::activeSatelliteIndex() const noexcept
{
    return activeSatelliteIndex_;
}

bool BaseCampaign::setActiveSatellite(std::size_t index) noexcept
{
    if (index >= hangar_.size()) {
        return false;
    }
    activeSatelliteIndex_ = index;
    return true;
}

HangarSatellite *BaseCampaign::activeSatellite() noexcept
{
    if (activeSatelliteIndex_ >= hangar_.size()) {
        return nullptr;
    }
    return &hangar_[activeSatelliteIndex_];
}

const HangarSatellite *BaseCampaign::activeSatellite() const noexcept
{
    if (activeSatelliteIndex_ >= hangar_.size()) {
        return nullptr;
    }
    return &hangar_[activeSatelliteIndex_];
}

bool BaseCampaign::unloadCargo(CargoHold &cargo)
{
    if (!cargo.isValid()) {
        return false;
    }
    for (const CargoMaterialEntry &entry : cargo.materials()) {
        (void)storage_.addMaterial(entry.material, entry.massKg);
    }
    for (const ComponentState &component : cargo.components().components()) {
        (void)storage_.addComponent(component);
    }
    cargo.clear();
    return true;
}

std::optional<std::size_t> BaseCampaign::buildSatellite(
    FrameVariant variant,
    std::string name,
    std::string *error)
{
    const std::vector<MaterialCost> recipe = starterFrameRecipe(variant);
    for (const MaterialCost &cost : recipe) {
        if (!storage_.hasMaterial(cost.material, cost.massKg)) {
            setError(error, "Not enough materials for the frame recipe.");
            return std::nullopt;
        }
    }
    for (const MaterialCost &cost : recipe) {
        (void)storage_.removeMaterial(cost.material, cost.massKg);
    }

    const std::string id = "sat-" + std::to_string(nextSatelliteNumber_);
    if (name.empty()) {
        name = "JANITOR-" + std::to_string(nextSatelliteNumber_);
    }
    ++nextSatelliteNumber_;
    hangar_.push_back(createEmptySatellite(variant, id, std::move(name)));
    return hangar_.size() - 1;
}

bool BaseCampaign::installComponentFromStorage(
    std::size_t satelliteIndex,
    std::size_t slotIndex,
    std::size_t componentIndex,
    std::string *error)
{
    if (satelliteIndex >= hangar_.size()) {
        setError(error, "No such satellite.");
        return false;
    }
    if (slotIndex >= StarterFrameSlotCount) {
        setError(error, "No such slot.");
        return false;
    }
    HangarSatellite &satellite = hangar_[satelliteIndex];
    if (satellite.slots[slotIndex].has_value()) {
        setError(error, "Slot is occupied.");
        return false;
    }
    const auto &stored = storage_.components().components();
    if (componentIndex >= stored.size()) {
        setError(error, "No such stored component.");
        return false;
    }
    const ComponentState &component = stored[componentIndex];
    if (!isSlotCompatible(component.family, starterFrameSlots()[slotIndex])) {
        setError(error, "Component type does not fit this slot.");
        return false;
    }
    auto taken = storage_.takeComponent(componentIndex);
    if (!taken.has_value()) {
        setError(error, "Could not take component from storage.");
        return false;
    }
    satellite.slots[slotIndex] = std::move(*taken);
    return true;
}

bool BaseCampaign::removeComponentToStorage(
    std::size_t satelliteIndex,
    std::size_t slotIndex,
    std::string *error)
{
    if (satelliteIndex >= hangar_.size()) {
        setError(error, "No such satellite.");
        return false;
    }
    if (slotIndex >= StarterFrameSlotCount) {
        setError(error, "No such slot.");
        return false;
    }
    auto &slot = hangar_[satelliteIndex].slots[slotIndex];
    if (!slot.has_value()) {
        setError(error, "Slot is empty.");
        return false;
    }
    if (!storage_.addComponent(*slot)) {
        setError(error, "Could not store component.");
        return false;
    }
    slot.reset();
    return true;
}

bool BaseCampaign::dismantleSatellite(
    std::size_t satelliteIndex,
    std::string *error)
{
    if (satelliteIndex >= hangar_.size()) {
        setError(error, "No such satellite.");
        return false;
    }
    if (hangar_.size() <= 1) {
        setError(error, "Cannot dismantle the last satellite.");
        return false;
    }

    const HangarSatellite satellite = hangar_[satelliteIndex];
    for (const auto &slot : satellite.slots) {
        if (slot.has_value()) {
            (void)storage_.addComponent(*slot);
        }
    }
    if (satellite.pdu.has_value()) {
        (void)storage_.addComponent(*satellite.pdu);
    }
    for (const MaterialCost &cost : starterFrameRecipe(satellite.frameVariant)) {
        const double recovered =
            cost.massKg * provisional::DismantleFrameMaterialRecoveryShare;
        if (recovered > 0.0) {
            (void)storage_.addMaterial(cost.material, recovered);
        }
    }

    hangar_.erase(hangar_.begin() + static_cast<std::ptrdiff_t>(satelliteIndex));
    if (activeSatelliteIndex_ >= hangar_.size()) {
        activeSatelliteIndex_ = hangar_.size() - 1;
    }
    return true;
}

bool BaseCampaign::canPrepareExpedition(
    const HangarSatellite &satellite) const noexcept
{
    for (const MaterialCost &cost : preparationKit(satellite.filledSlotCount())) {
        if (!storage_.hasMaterial(cost.material, cost.massKg)) {
            return false;
        }
    }
    return true;
}

bool BaseCampaign::consumePreparationKit(
    const HangarSatellite &satellite) noexcept
{
    if (!canPrepareExpedition(satellite)) {
        return false;
    }
    for (const MaterialCost &cost : preparationKit(satellite.filledSlotCount())) {
        (void)storage_.removeMaterial(cost.material, cost.massKg);
    }
    return true;
}

bool BaseCampaign::repairFrame(
    std::size_t satelliteIndex,
    RepairSize size,
    std::string *error)
{
    if (satelliteIndex >= hangar_.size()) {
        setError(error, "No such satellite.");
        return false;
    }
    HangarSatellite &satellite = hangar_[satelliteIndex];
    if (!(satellite.frameCondition > 0.0)) {
        setError(error, "Frame is destroyed and must be replaced.");
        return false;
    }
    const double maximum = satellite.frameMaxCondition();
    if (satellite.frameCondition >= maximum - ComparisonTolerance) {
        setError(error, "Frame is already at maximum condition.");
        return false;
    }
    const RepairCost cost = computeRepairCost(
        ComponentFamily::Frame, satellite.frameCondition, maximum, size);
    if (!hasRepairStock(storage_, cost.materials, cost.costKg)) {
        setError(error, "Not enough repair material.");
        return false;
    }
    consumeRepairStock(storage_, cost.materials, cost.costKg);
    satellite.frameCondition += cost.gain;
    return true;
}

bool BaseCampaign::repairPdu(
    std::size_t satelliteIndex,
    RepairSize size,
    std::string *error)
{
    if (satelliteIndex >= hangar_.size()) {
        setError(error, "No such satellite.");
        return false;
    }
    HangarSatellite &satellite = hangar_[satelliteIndex];
    if (!satellite.pdu.has_value()) {
        setError(error, "The PDU is destroyed and must be replaced.");
        return false;
    }
    ComponentState &pdu = *satellite.pdu;
    if (!(pdu.condition > 0.0)) {
        setError(error, "The PDU is destroyed and must be replaced.");
        return false;
    }
    if (pdu.condition >= 1.0 - ComparisonTolerance) {
        setError(error, "The PDU is already at maximum condition.");
        return false;
    }
    const RepairCost cost = computeRepairCost(
        ComponentFamily::Pdu, pdu.condition, 1.0, size);
    if (!hasRepairStock(storage_, cost.materials, cost.costKg)) {
        setError(error, "Not enough repair material.");
        return false;
    }
    consumeRepairStock(storage_, cost.materials, cost.costKg);
    pdu.condition += cost.gain;
    return true;
}

bool BaseCampaign::repairSlotComponent(
    std::size_t satelliteIndex,
    std::size_t slotIndex,
    RepairSize size,
    std::string *error)
{
    if (satelliteIndex >= hangar_.size()) {
        setError(error, "No such satellite.");
        return false;
    }
    if (slotIndex >= StarterFrameSlotCount) {
        setError(error, "No such slot.");
        return false;
    }
    auto &slot = hangar_[satelliteIndex].slots[slotIndex];
    if (!slot.has_value()) {
        setError(error, "Slot is empty.");
        return false;
    }
    ComponentState &component = *slot;
    if (!(component.condition > 0.0)) {
        setError(error, "Component is destroyed and must be replaced.");
        return false;
    }
    if (component.condition >= 1.0 - ComparisonTolerance) {
        setError(error, "Component is already at maximum condition.");
        return false;
    }
    const RepairCost cost = computeRepairCost(
        component.family, component.condition, 1.0, size);
    if (!hasRepairStock(storage_, cost.materials, cost.costKg)) {
        setError(error, "Not enough repair material.");
        return false;
    }
    consumeRepairStock(storage_, cost.materials, cost.costKg);
    component.condition += cost.gain;
    return true;
}

RepairQuote BaseCampaign::quoteFrameRepair(
    std::size_t satelliteIndex,
    RepairSize size) const
{
    if (satelliteIndex >= hangar_.size()) {
        return RepairQuote{};
    }
    const HangarSatellite &satellite = hangar_[satelliteIndex];
    return makeRepairQuote(
        ComponentFamily::Frame, satellite.frameCondition,
        satellite.frameMaxCondition(), size, storage_);
}

RepairQuote BaseCampaign::quotePduRepair(
    std::size_t satelliteIndex,
    RepairSize size) const
{
    if (satelliteIndex >= hangar_.size()) {
        return RepairQuote{};
    }
    const HangarSatellite &satellite = hangar_[satelliteIndex];
    if (!satellite.pdu.has_value()) {
        RepairQuote quote;
        quote.status = RepairQuoteStatus::MissingTarget;
        return quote;
    }
    return makeRepairQuote(
        ComponentFamily::Pdu, satellite.pdu->condition, 1.0, size, storage_);
}

RepairQuote BaseCampaign::quoteSlotRepair(
    std::size_t satelliteIndex,
    std::size_t slotIndex,
    RepairSize size) const
{
    if (satelliteIndex >= hangar_.size()) {
        return RepairQuote{};
    }
    if (slotIndex >= StarterFrameSlotCount
        || !hangar_[satelliteIndex].slots[slotIndex].has_value()) {
        RepairQuote quote;
        quote.status = RepairQuoteStatus::MissingTarget;
        return quote;
    }
    const ComponentState &component =
        *hangar_[satelliteIndex].slots[slotIndex];
    return makeRepairQuote(
        component.family, component.condition, 1.0, size, storage_);
}

bool BaseCampaign::buildSparePdu(std::string *error)
{
    const std::vector<MaterialCost> recipe = sparePduRecipe();
    for (const MaterialCost &cost : recipe) {
        if (!storage_.hasMaterial(cost.material, cost.massKg)) {
            setError(error, "Not enough materials for a spare PDU.");
            return false;
        }
    }
    for (const MaterialCost &cost : recipe) {
        (void)storage_.removeMaterial(cost.material, cost.massKg);
    }
    if (!storage_.addComponent(makeStarterComponent(StarterPduDefinitionId))) {
        setError(error, "Could not store the spare PDU.");
        return false;
    }
    return true;
}

bool BaseCampaign::installReplacementPdu(
    std::size_t satelliteIndex,
    std::string *error)
{
    if (satelliteIndex >= hangar_.size()) {
        setError(error, "No such satellite.");
        return false;
    }
    HangarSatellite &satellite = hangar_[satelliteIndex];
    if (satellite.pdu.has_value()) {
        setError(error, "The PDU fitting is already present.");
        return false;
    }
    const auto &components = storage_.components().components();
    for (std::size_t index = 0; index < components.size(); ++index) {
        if (components[index].family == ComponentFamily::Pdu) {
            auto taken = storage_.takeComponent(index);
            if (!taken.has_value()) {
                setError(error, "Could not take the spare PDU.");
                return false;
            }
            satellite.pdu = std::move(*taken);
            return true;
        }
    }
    setError(error, "No spare PDU in base storage.");
    return false;
}

bool BaseCampaign::emergencyRepairSlotComponent(
    HangarSatellite &satellite,
    std::size_t slotIndex,
    CargoHold &cargo,
    EmergencyRepairTracker &tracker,
    std::string *error)
{
    if (slotIndex >= StarterFrameSlotCount) {
        setError(error, "No such slot.");
        return false;
    }
    auto &slot = satellite.slots[slotIndex];
    if (!slot.has_value()) {
        setError(error, "Slot is empty.");
        return false;
    }
    if (tracker.slotUsed[slotIndex]) {
        setError(error, "Emergency repair already used for this component this flight.");
        return false;
    }
    ComponentState &component = *slot;
    if (!(component.condition > 0.0)) {
        setError(error, "Component is destroyed and must be replaced.");
        return false;
    }
    if (component.condition >= 1.0 - ComparisonTolerance) {
        setError(error, "Component is already at maximum condition.");
        return false;
    }
    const double gain = std::min(
        provisional::EmergencyRepairConditionGain, 1.0 - component.condition);
    const auto materials = repairMaterialsFor(component.family);
    const double costKg =
        gain * repairKgPerFullConditionFor(component.family);
    if (!hasRepairStock(cargo, materials, costKg)) {
        setError(error, "Not enough loose repair stock on board.");
        return false;
    }
    consumeRepairStock(cargo, materials, costKg);
    component.condition += gain;
    tracker.slotUsed[slotIndex] = true;
    return true;
}

namespace {
std::string componentDisplayNameFor(const ComponentState &component)
{
    const ComponentDefinition *definition =
        findComponentDefinition(component.definitionId);
    if (definition != nullptr) {
        return std::string(definition->displayName);
    }
    return component.definitionId;
}
} // namespace

CollisionDamageResult BaseCampaign::applyCollisionDamage(
    HangarSatellite &satellite,
    double relativeSpeedKmPerS) noexcept
{
    CollisionDamageResult result;
    const CollisionDamageSplit split =
        collisionDamageSplit(relativeSpeedKmPerS, satellite.frameVariant);
    if (split.frameLoss > 0.0 && satellite.frameCondition > 0.0) {
        result.frameLoss = std::min(satellite.frameCondition, split.frameLoss);
        satellite.frameCondition -= result.frameLoss;
        if (satellite.frameCondition < 0.0) {
            satellite.frameCondition = 0.0;
        }
    }
    if (!(split.installedPartsTotal > 0.0)) {
        return result;
    }
    std::size_t installedCount = satellite.filledSlotCount();
    if (satellite.pdu.has_value()) {
        ++installedCount;
    }
    if (installedCount == 0) {
        return result;
    }
    const double perPart =
        split.installedPartsTotal / static_cast<double>(installedCount);
    result.installedPartLossPerPart = perPart;
    for (std::size_t index = 0; index < satellite.slots.size(); ++index) {
        if (!satellite.slots[index].has_value()) {
            continue;
        }
        const std::string name =
            componentDisplayNameFor(*satellite.slots[index]);
        const DamageResult damage =
            damageSlotComponent(satellite, index, perPart);
        if (damage == DamageResult::None) {
            continue;
        }
        ++result.damagedParts;
        if (damage == DamageResult::Destroyed) {
            ++result.destroyedParts;
            result.destroyedPartNames.push_back(name);
        }
    }
    if (satellite.pdu.has_value()) {
        const std::string name = componentDisplayNameFor(*satellite.pdu);
        const DamageResult damage = damagePdu(satellite, perPart);
        if (damage != DamageResult::None) {
            ++result.damagedParts;
            if (damage == DamageResult::Destroyed) {
                ++result.destroyedParts;
                result.destroyedPartNames.push_back(name);
            }
        }
    }
    return result;
}

DamageResult BaseCampaign::damageSlotComponent(
    HangarSatellite &satellite,
    std::size_t slotIndex,
    double conditionLoss)
{
    if (slotIndex >= StarterFrameSlotCount) {
        return DamageResult::None;
    }
    auto &slot = satellite.slots[slotIndex];
    if (!slot.has_value() || !std::isfinite(conditionLoss)
        || conditionLoss <= 0.0) {
        return DamageResult::None;
    }
    if (slot->condition - conditionLoss <= 0.0) {
        slot.reset();
        return DamageResult::Destroyed;
    }
    slot->condition -= conditionLoss;
    return DamageResult::Damaged;
}

DamageResult BaseCampaign::damagePdu(
    HangarSatellite &satellite,
    double conditionLoss)
{
    if (!satellite.pdu.has_value() || !std::isfinite(conditionLoss)
        || conditionLoss <= 0.0) {
        return DamageResult::None;
    }
    if (satellite.pdu->condition - conditionLoss <= 0.0) {
        satellite.pdu.reset();
        return DamageResult::Destroyed;
    }
    satellite.pdu->condition -= conditionLoss;
    return DamageResult::Damaged;
}

BasePowerState &BaseCampaign::basePower() noexcept
{
    return basePower_;
}

const BasePowerState &BaseCampaign::basePower() const noexcept
{
    return basePower_;
}

void BaseCampaign::advanceTime(double simulationSeconds) noexcept
{
    if (!std::isfinite(simulationSeconds) || simulationSeconds <= 0.0) {
        return;
    }
    campaignTimeSeconds_ += simulationSeconds;
}

double BaseCampaign::timeSeconds() const noexcept
{
    return campaignTimeSeconds_;
}

bool BaseCampaign::loseActiveSatellite(const OrbitalState &lastState)
{
    if (!lastState.isFinite() || hangar_.empty()
        || activeSatelliteIndex_ >= hangar_.size()) {
        return false;
    }
    const HangarSatellite &satellite = hangar_[activeSatelliteIndex_];
    LostSatelliteRecord record;
    record.originalId = satellite.id;
    record.name = satellite.name;
    record.frameVariant = satellite.frameVariant;
    record.frameCondition = satellite.frameCondition;
    record.slots = satellite.slots;
    record.pdu = satellite.pdu;
    record.lastState = lastState;
    record.lostAtTimeSeconds = campaignTimeSeconds_;
    lostSatellites_.push_back(std::move(record));

    hangar_.erase(
        hangar_.begin() + static_cast<std::ptrdiff_t>(activeSatelliteIndex_));
    if (activeSatelliteIndex_ >= hangar_.size()) {
        activeSatelliteIndex_ = hangar_.empty() ? 0 : hangar_.size() - 1;
    }
    return true;
}

const std::vector<LostSatelliteRecord> &BaseCampaign::lostSatellites() const noexcept
{
    return lostSatellites_;
}

std::vector<LostSatelliteSummary> BaseCampaign::lostSatelliteSummaries() const
{
    std::vector<LostSatelliteSummary> summaries;
    summaries.reserve(lostSatellites_.size());
    for (const LostSatelliteRecord &record : lostSatellites_) {
        LostSatelliteSummary summary;
        summary.originalId = record.originalId;
        summary.name = record.name;
        summary.frameVariant = record.frameVariant;
        summary.timeSinceLossSeconds = std::max(
            0.0, campaignTimeSeconds_ - record.lostAtTimeSeconds);
        summary.lastKnownPositionKm = record.lastState.positionKm;
        summary.lastKnownRadiusKm = std::hypot(
            record.lastState.positionKm.x, record.lastState.positionKm.y);
        summary.recoverablePieceCount = static_cast<std::size_t>(std::count_if(
            record.slots.begin(), record.slots.end(),
            [](const auto &slot) { return slot.has_value(); }));
        summary.recoverablePieceCount += record.pdu.has_value() ? 1U : 0U;
        summaries.push_back(std::move(summary));
    }
    return summaries;
}

bool BaseCampaign::removeLostSatellite(std::size_t index) noexcept
{
    if (index >= lostSatellites_.size()) {
        return false;
    }
    lostSatellites_.erase(
        lostSatellites_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

std::vector<LostSalvageObject> lostSatelliteSalvageObjects(
    const LostSatelliteRecord &record,
    double nowSeconds,
    std::uint64_t firstDebrisId)
{
    std::vector<LostSalvageObject> objects;
    if (!record.lastState.isFinite()) {
        return objects;
    }
    const double radiusKm = std::hypot(
        record.lastState.positionKm.x, record.lastState.positionKm.y);
    if (!std::isfinite(radiusKm) || radiusKm <= 0.0) {
        return objects;
    }
    const double referenceNow = std::isfinite(nowSeconds)
        ? nowSeconds
        : record.lostAtTimeSeconds;
    const double elapsedSeconds = std::max(0.0, referenceNow - record.lostAtTimeSeconds);
    const double hours = elapsedSeconds / 3600.0;
    const double generalDegradation =
        provisional::LostDegradationPerHour * hours;
    const double cpuExtraDegradation =
        provisional::LostCpuExtraDegradationPerHour * hours;
    const double drift =
        provisional::LostDriftRadiansPerHour * hours;

    const double angularMomentum = record.lastState.positionKm.x
            * record.lastState.velocityKmPerSecond.y
        - record.lastState.positionKm.y
            * record.lastState.velocityKmPerSecond.x;
    const double direction = angularMomentum >= 0.0 ? 1.0 : -1.0;
    const double baseAngle = std::atan2(
        record.lastState.positionKm.y, record.lastState.positionKm.x);
    const double circularSpeed = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2
        / radiusKm);

    std::size_t pieceIndex = 0;
    std::uint64_t nextId = firstDebrisId;
    const auto makeState = [&](std::size_t index) {
        const double separation =
            provisional::LostInitialSeparationRadians
                * static_cast<double>(index + 1)
            + drift * static_cast<double>(index + 1);
        const double angle = baseAngle + direction * separation;
        const double ct = std::cos(angle);
        const double st = std::sin(angle);
        return OrbitalState{
            {radiusKm * ct, radiusKm * st},
            {-direction * circularSpeed * st, direction * circularSpeed * ct},
        };
    };
    const auto addComponentPiece = [&](const ComponentState &part) {
        const bool cpu = part.family == ComponentFamily::Cpu;
        const double condition = std::max(
            provisional::LostMinimumRecoveredCondition,
            part.condition - generalDegradation
                - (cpu ? cpuExtraDegradation : 0.0));
        ComponentState recovered = part;
        recovered.condition = std::min(1.0, std::max(0.0, condition));
        const ComponentDefinition *definition =
            findComponentDefinition(part.definitionId);
        const std::string partName = definition != nullptr
            ? std::string(definition->displayName)
            : part.definitionId;
        LostSalvageObject object;
        object.debrisId = nextId++;
        object.name = record.name + " / " + partName;
        object.state = makeState(pieceIndex);
        SalvageYield yield;
        yield.materials.push_back(MaterialYield{CargoMaterial::ScrapMetal, 1.0});
        yield.component = recovered;
        object.passYields.push_back(std::move(yield));
        objects.push_back(std::move(object));
        ++pieceIndex;
    };

    for (const auto &slot : record.slots) {
        if (slot.has_value()) {
            addComponentPiece(*slot);
        }
    }
    if (record.pdu.has_value()) {
        addComponentPiece(*record.pdu);
    }

    SalvageYield frameYield;
    for (const MaterialCost &cost : starterFrameRecipe(record.frameVariant)) {
        const double recoveredMass = cost.massKg
            * provisional::DismantleFrameMaterialRecoveryShare;
        if (recoveredMass > 0.0) {
            frameYield.materials.push_back(
                MaterialYield{cost.material, recoveredMass});
        }
    }
    if (!frameYield.materials.empty()) {
        LostSalvageObject object;
        object.debrisId = nextId++;
        object.name = record.name + " / Frame Debris";
        object.state = makeState(pieceIndex);
        object.passYields.push_back(std::move(frameYield));
        objects.push_back(std::move(object));
        ++pieceIndex;
    }
    return objects;
}

// --- Provisional text serialization ---------------------------------------

std::string serializeCampaign(const BaseCampaign &campaign)
{
    std::ostringstream out;
    out << "ORBIT_CAMPAIGN 1\n";
    out << "NEXT_ID " << campaign.nextSatelliteNumber_ << '\n';
    out << "POWER " << campaign.basePower_.chargeUnits << '\n';
    out << "ACTIVE " << campaign.activeSatelliteIndex_ << '\n';
    out << "TIME " << campaign.campaignTimeSeconds_ << '\n';

    constexpr std::array<CargoMaterial, CargoMaterialCount> orderedMaterials{{
        CargoMaterial::ScrapMetal,
        CargoMaterial::Electronics,
        CargoMaterial::OrdinaryMetal,
        CargoMaterial::MetalSheeting,
        CargoMaterial::Cables,
        CargoMaterial::Insulation,
    }};
    for (const CargoMaterial material : orderedMaterials) {
        const double massKg = campaign.storage_.materialMassKg(material);
        if (massKg > 0.0) {
            out << "MAT " << static_cast<int>(material) << ' ' << massKg << '\n';
        }
    }
    for (const ComponentState &component
         : campaign.storage_.components().components()) {
        out << "SCOMP ";
        writeComponent(out, component);
        out << '\n';
    }
    for (const HangarSatellite &satellite : campaign.hangar_) {
        out << "SATELLITE " << std::quoted(satellite.id) << ' '
            << std::quoted(satellite.name) << ' '
            << static_cast<int>(satellite.frameVariant) << ' '
            << satellite.frameCondition << '\n';
        out << "PDU " << (satellite.pdu.has_value() ? 1 : 0);
        if (satellite.pdu.has_value()) {
            out << ' ';
            writeComponent(out, *satellite.pdu);
        }
        out << '\n';
        for (std::size_t index = 0; index < satellite.slots.size(); ++index) {
            if (!satellite.slots[index].has_value()) {
                continue;
            }
            out << "SLOT " << index << ' ';
            writeComponent(out, *satellite.slots[index]);
            out << '\n';
        }
        out << "END_SATELLITE\n";
    }
    for (const LostSatelliteRecord &record : campaign.lostSatellites_) {
        out << "LOSSSAT " << std::quoted(record.originalId) << ' '
            << std::quoted(record.name) << ' '
            << static_cast<int>(record.frameVariant) << ' '
            << record.frameCondition << ' '
            << record.lostAtTimeSeconds << '\n';
        out << "LOSTSTATE " << record.lastState.positionKm.x << ' '
            << record.lastState.positionKm.y << ' '
            << record.lastState.velocityKmPerSecond.x << ' '
            << record.lastState.velocityKmPerSecond.y << '\n';
        out << "LOSTPDU " << (record.pdu.has_value() ? 1 : 0);
        if (record.pdu.has_value()) {
            out << ' ';
            writeComponent(out, *record.pdu);
        }
        out << '\n';
        for (std::size_t index = 0; index < record.slots.size(); ++index) {
            if (!record.slots[index].has_value()) {
                continue;
            }
            out << "LOSTSLOT " << index << ' ';
            writeComponent(out, *record.slots[index]);
            out << '\n';
        }
        out << "END_LOSSSAT\n";
    }
    return out.str();
}

bool deserializeCampaign(const std::string &text, BaseCampaign &campaign) noexcept
{
    try {
        std::istringstream in(text);
        std::string line;
        if (!std::getline(in, line) || line != "ORBIT_CAMPAIGN 1") {
            return false;
        }

        BaseCampaign parsed;
        parsed.storage_.clear();
        parsed.hangar_.clear();
        parsed.activeSatelliteIndex_ = 0;
        parsed.basePower_.reset();

        bool sawNextId = false;
        bool sawPower = false;
        bool inSatellite = false;
        HangarSatellite current;
        bool inLostSatellite = false;
        LostSatelliteRecord currentLost;

        while (std::getline(in, line)) {
            if (line.empty()) {
                continue;
            }
            std::istringstream row(line);
            std::string tag;
            row >> tag;
            if (tag == "NEXT_ID") {
                row >> parsed.nextSatelliteNumber_;
                sawNextId = !row.fail();
            } else if (tag == "POWER") {
                row >> parsed.basePower_.chargeUnits;
                sawPower = !row.fail();
            } else if (tag == "ACTIVE") {
                if (!(row >> parsed.activeSatelliteIndex_)) {
                    return false;
                }
            } else if (tag == "TIME") {
                double timeSeconds = 0.0;
                if (!(row >> timeSeconds) || !std::isfinite(timeSeconds)
                    || timeSeconds < 0.0) {
                    return false;
                }
                parsed.campaignTimeSeconds_ = timeSeconds;
            } else if (tag == "MAT") {
                int material = 0;
                double massKg = 0.0;
                if (!(row >> material >> massKg)) {
                    return false;
                }
                if (!parsed.storage_.addMaterial(
                        static_cast<CargoMaterial>(material), massKg)) {
                    return false;
                }
            } else if (tag == "SCOMP") {
                ComponentState component;
                if (!readComponent(row, component)
                    || !parsed.storage_.addComponent(component)) {
                    return false;
                }
            } else if (tag == "SATELLITE") {
                if (inSatellite || inLostSatellite) {
                    return false;
                }
                std::string id;
                std::string name;
                int variant = 0;
                double frameCondition = 0.0;
                if (!(row >> std::quoted(id) >> std::quoted(name)
                          >> variant >> frameCondition)) {
                    return false;
                }
                if (variant < static_cast<int>(FrameVariant::StandardMetal)
                    || variant > static_cast<int>(FrameVariant::ScrapMix)) {
                    return false;
                }
                current = createEmptySatellite(
                    static_cast<FrameVariant>(variant),
                    std::move(id),
                    std::move(name));
                current.frameCondition = frameCondition;
                inSatellite = true;
            } else if (tag == "PDU") {
                if (!inSatellite) {
                    return false;
                }
                int hasPdu = 0;
                if (!(row >> hasPdu) || (hasPdu != 0 && hasPdu != 1)) {
                    return false;
                }
                if (hasPdu == 1) {
                    ComponentState component;
                    if (!readComponent(row, component)
                        || component.family != ComponentFamily::Pdu) {
                        return false;
                    }
                    current.pdu = component;
                } else {
                    current.pdu.reset();
                }
            } else if (tag == "SLOT") {
                if (!inSatellite) {
                    return false;
                }
                std::size_t index = 0;
                if (!(row >> index) || index >= StarterFrameSlotCount) {
                    return false;
                }
                ComponentState component;
                if (!readComponent(row, component)
                    || !isSlotCompatible(
                        component.family, starterFrameSlots()[index])) {
                    return false;
                }
                current.slots[index] = component;
            } else if (tag == "END_SATELLITE") {
                if (!inSatellite) {
                    return false;
                }
                parsed.hangar_.push_back(std::move(current));
                current = HangarSatellite{};
                inSatellite = false;
            } else if (tag == "LOSSSAT") {
                if (inSatellite || inLostSatellite) {
                    return false;
                }
                int variant = 0;
                if (!(row >> std::quoted(currentLost.originalId)
                          >> std::quoted(currentLost.name)
                          >> variant
                          >> currentLost.frameCondition
                          >> currentLost.lostAtTimeSeconds)) {
                    return false;
                }
                if (variant < static_cast<int>(FrameVariant::StandardMetal)
                    || variant > static_cast<int>(FrameVariant::ScrapMix)) {
                    return false;
                }
                currentLost.frameVariant = static_cast<FrameVariant>(variant);
                inLostSatellite = true;
            } else if (tag == "LOSTSTATE") {
                if (!inLostSatellite) {
                    return false;
                }
                if (!(row >> currentLost.lastState.positionKm.x
                          >> currentLost.lastState.positionKm.y
                          >> currentLost.lastState.velocityKmPerSecond.x
                          >> currentLost.lastState.velocityKmPerSecond.y)) {
                    return false;
                }
            } else if (tag == "LOSTPDU") {
                if (!inLostSatellite) {
                    return false;
                }
                int hasPdu = 0;
                if (!(row >> hasPdu) || (hasPdu != 0 && hasPdu != 1)) {
                    return false;
                }
                if (hasPdu == 1) {
                    ComponentState component;
                    if (!readComponent(row, component)
                        || component.family != ComponentFamily::Pdu) {
                        return false;
                    }
                    currentLost.pdu = component;
                } else {
                    currentLost.pdu.reset();
                }
            } else if (tag == "LOSTSLOT") {
                if (!inLostSatellite) {
                    return false;
                }
                std::size_t index = 0;
                if (!(row >> index) || index >= StarterFrameSlotCount) {
                    return false;
                }
                ComponentState component;
                if (!readComponent(row, component)
                    || !isSlotCompatible(
                        component.family, starterFrameSlots()[index])) {
                    return false;
                }
                currentLost.slots[index] = component;
            } else if (tag == "END_LOSSSAT") {
                if (!inLostSatellite) {
                    return false;
                }
                const HangarSatellite probe = createEmptySatellite(
                    currentLost.frameVariant,
                    currentLost.originalId,
                    currentLost.name);
                if (!std::isfinite(currentLost.frameCondition)
                    || currentLost.frameCondition < 0.0
                    || currentLost.frameCondition
                        > probe.frameMaxCondition() + ComparisonTolerance
                    || !currentLost.lastState.isFinite()
                    || !std::isfinite(currentLost.lostAtTimeSeconds)
                    || currentLost.lostAtTimeSeconds < 0.0) {
                    return false;
                }
                parsed.lostSatellites_.push_back(std::move(currentLost));
                currentLost = LostSatelliteRecord{};
                inLostSatellite = false;
            }
        }

        if (inSatellite || inLostSatellite || !sawNextId || !sawPower) {
            return false;
        }
        for (const HangarSatellite &satellite : parsed.hangar_) {
            if (!std::isfinite(satellite.frameCondition)
                || satellite.frameCondition < 0.0
                || satellite.frameCondition
                    > satellite.frameMaxCondition() + ComparisonTolerance) {
                return false;
            }
        }
        if (parsed.hangar_.empty()) {
            if (parsed.activeSatelliteIndex_ != 0) {
                return false;
            }
        } else if (parsed.activeSatelliteIndex_ >= parsed.hangar_.size()) {
            return false;
        }
        if (parsed.nextSatelliteNumber_ == 0) {
            return false;
        }

        campaign = std::move(parsed);
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace orbit::core
