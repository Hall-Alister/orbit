#pragma once

#include "CargoHold.h"
#include "ComponentCatalog.h"
#include "SalvageField.h"
#include "Vector2.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace orbit::core {

// Provisional Milestone C first-slice tuning values. They are realistic
// placeholders authorised by D-125 and are NOT final balance. Replace them
// when the owner sets final values.
namespace provisional {
inline constexpr double StationOrbitRadiusKm = 7400.0;
inline constexpr double StationInitialAngleRadians = 0.4655;
inline constexpr double StationDockingRadiusKm = 450.0;
// Prototype field passes graze at about 86-250 km for the large wrecks, so
// 120 km lets close passes register as collisions. Provisional, not final.
inline constexpr double CollisionRadiusKm = 120.0;
inline constexpr double BasePowerCapacityUnits = 100.0;
inline constexpr double BasePowerDrainUnitsPerSimHour = 1.0;
inline constexpr double BasePowerWarningFraction = 0.25;
// Prototype field passes have relative speeds near 0.5-1.1 km/s. A 2 km/s
// reference speed gives 25% loss at 2 km/s so close passes of the large
// wrecks cause meaningful frame wear. Provisional, not final balance.
inline constexpr double CollisionReferenceSpeedKmPerS = 2.0;
inline constexpr double CollisionDamageAtReferenceSpeed = 0.25;
// D-129 (30 December 2026): one collision splits its damage. The frame takes
// 75% of the hit (with the frame variant's impact multiplier); installed
// parts take 25% in total, split equally across every installed slot part and
// the fixed PDU. Empty slots take no share. Provisional shares, not final.
inline constexpr double CollisionFrameShare = 0.75;
inline constexpr double CollisionInstalledPartsShare = 0.25;
// D-130 (30 December 2026): condition warnings at 80%, 50%, and 30% for the
// frame and each installed part separately.
inline constexpr std::array<double, 3> ConditionWarningThresholds{
    0.80, 0.50, 0.30};
// D-130: the section 9.1 failure rule counts a part below 10% condition.
inline constexpr double ComponentFailureConditionThreshold = 0.10;
inline constexpr double DismantleFrameMaterialRecoveryShare = 0.5;
inline constexpr double SmallRepairConditionGain = 0.20;
inline constexpr double LargeRepairConditionGain = 0.50;
inline constexpr double EmergencyRepairConditionGain = 0.10;

// Provisional New Run base storage stock so the starter satellite can be
// prepared and repaired at the start of a campaign. Not final balance.
inline constexpr double StarterScrapMetalKg = 40.0;
inline constexpr double StarterOrdinaryMetalKg = 60.0;
inline constexpr double StarterMetalSheetingKg = 20.0;
inline constexpr double StarterElectronicsKg = 10.0;
inline constexpr double StarterCablesKg = 6.0;
inline constexpr double StarterInsulationKg = 6.0;

// Provisional lost-satellite recovery values. A longer delay degrades parts
// more (CPU degrades faster in the cold) and separates them farther apart.
inline constexpr double LostDegradationPerHour = 0.03;
inline constexpr double LostCpuExtraDegradationPerHour = 0.03;
inline constexpr double LostMinimumRecoveredCondition = 0.05;
inline constexpr double LostDriftRadiansPerHour = 0.05;
inline constexpr double LostInitialSeparationRadians = 0.02;
inline constexpr double LostSalvageObjectRadiusKm = 7000.0;
} // namespace provisional

enum class RepairSize {
    Small,
    Large
};

// Provisional condition gain of one station repair action (D-110).
[[nodiscard]] double repairConditionGain(RepairSize size) noexcept;

// Read-only repair plan used by the station menu. It uses the same rules as
// the repair actions so presentation code does not repeat cost calculations.
enum class RepairQuoteStatus {
    NoSatellite,
    MissingTarget,
    Destroyed,
    AtMaximum,
    Ready
};

struct RepairQuote final {
    RepairQuoteStatus status = RepairQuoteStatus::NoSatellite;
    double currentCondition = 0.0;
    double maximumCondition = 1.0;
    double requestedGain = 0.0;
    double gain = 0.0;
    double costKg = 0.0;
    double haveKg = 0.0;
    std::vector<CargoMaterial> materials;
};

// Unlimited base storage (D-076): material masses and loose component
// instances. Base storage is separate from the limited onboard CargoHold.
class BaseStorage final {
public:
    [[nodiscard]] bool addMaterial(CargoMaterial material, double massKg) noexcept;
    [[nodiscard]] bool removeMaterial(CargoMaterial material, double massKg) noexcept;
    [[nodiscard]] bool hasMaterial(CargoMaterial material, double massKg) const noexcept;
    [[nodiscard]] double materialMassKg(CargoMaterial material) const noexcept;
    [[nodiscard]] double totalMaterialMassKg() const noexcept;
    [[nodiscard]] std::vector<CargoMaterialEntry> materials() const;

    [[nodiscard]] bool addComponent(const ComponentState &component);
    [[nodiscard]] const ComponentInventory &components() const noexcept;
    [[nodiscard]] std::optional<ComponentState> takeComponent(std::size_t index);

    void clear() noexcept;

private:
    std::array<double, CargoMaterialCount> materialMasses_{};
    double totalMaterialMassKg_ = 0.0;
    ComponentInventory components_;
};

// One satellite in the hangar: a starter frame with material variant, eight
// typed slots, and the fixed PDU fitting (D-104, D-108, D-120, D-124).
struct HangarSatellite final {
    std::string id;
    std::string name;
    FrameVariant frameVariant = FrameVariant::StandardMetal;
    double frameCondition = 1.0;
    std::array<std::optional<ComponentState>, StarterFrameSlotCount> slots{};
    std::optional<ComponentState> pdu;

    [[nodiscard]] bool isLaunchReady() const noexcept;
    [[nodiscard]] std::size_t filledSlotCount() const noexcept;
    [[nodiscard]] double frameMaxCondition() const noexcept;
    [[nodiscard]] double totalInstalledMassKg() const noexcept;
    [[nodiscard]] std::optional<std::size_t> firstEmptySlot() const noexcept;
};

// Ready-to-fly starter satellite (D-103, D-124): standard-metal starter frame,
// every slot filled with the lowest-quality core part, fixed PDU fitted.
[[nodiscard]] HangarSatellite createStarterSatellite(std::string id = "sat-1");

// Empty starter-frame satellite created by construction. Every slot is empty.
[[nodiscard]] HangarSatellite createEmptySatellite(
    FrameVariant variant,
    std::string id,
    std::string name);

// Automatic docking rule (D-122): entering the station radius docks the
// satellite.
[[nodiscard]] bool isInsideStationRadius(
    Vector2 satellitePositionKm,
    Vector2 stationPositionKm,
    double radiusKm = provisional::StationDockingRadiusKm) noexcept;

// Prototype station position: a circular orbit at a different radius from the
// launch orbit. The station moves slower than the satellite, so a coasting
// satellite meets the station once, after a long drift (D-122). This is a
// provisional model for the playable slice.
[[nodiscard]] Vector2 prototypeStationPositionKm(double simulationSeconds) noexcept;

// Speed-based collision damage split (D-126, D-129). The frame takes the
// frame share, with the variant's impact multiplier (D-115). Installed parts
// take the remaining share in total. Values are fractions of condition.
struct CollisionDamageSplit final {
    double frameLoss = 0.0;
    double installedPartsTotal = 0.0;
};
[[nodiscard]] CollisionDamageSplit collisionDamageSplit(
    double relativeSpeedKmPerS,
    FrameVariant variant) noexcept;

// Frame loss for a collision (the same value as collisionDamageSplit().frameLoss).
[[nodiscard]] double collisionConditionLoss(
    double relativeSpeedKmPerS,
    FrameVariant variant) noexcept;

// D-130: warning band for a condition value. Returns how many of the warning
// thresholds (80%, 50%, 30%) the condition has reached: 0 (above 80%) to 3
// (at or below 30%).
[[nodiscard]] int conditionWarningLevel(double condition) noexcept;
// D-130 display classification for a frame or installed component. Threshold
// decisions stay in the core so UI adapters only present the result.
[[nodiscard]] std::string_view conditionStatusLabel(double condition) noexcept;

// D-130: section 9.1 failure rule. True when all eight slots are empty or hold
// a part below 10% condition, and the fixed PDU is missing or below 10%
// condition. Destroyed parts and empty slots count as below 10%. The frame is
// not part of this check; the frame has its own 0% loss rule.
[[nodiscard]] bool allInstalledComponentsBelowFailureCondition(
    const HangarSatellite &satellite) noexcept;

// Very simple provisional base drain (D-128): slow power drain that gives
// warnings but never causes failure. Not a final base-power rule.
struct BasePowerState final {
    double chargeUnits = provisional::BasePowerCapacityUnits;

    [[nodiscard]] double fraction() const noexcept;
    [[nodiscard]] bool isWarning() const noexcept;
    [[nodiscard]] bool isDepleted() const noexcept;
    void reset() noexcept;
    [[nodiscard]] bool advanceSimSeconds(double simulationSeconds) noexcept;
};

enum class DamageResult {
    None,
    Damaged,
    Destroyed
};

// Result of one collision on a satellite (D-129).
struct CollisionDamageResult final {
    double frameLoss = 0.0;
    double installedPartLossPerPart = 0.0;
    std::size_t damagedParts = 0;
    std::size_t destroyedParts = 0;
    std::vector<std::string> destroyedPartNames;
};

// A lost satellite kept as debris until its parts are salvaged. The frame
// condition and part conditions at the moment of loss are kept in the usual
// satellite fields.
struct LostSatelliteRecord final {
    std::string originalId;
    std::string name;
    FrameVariant frameVariant = FrameVariant::StandardMetal;
    double frameCondition = 0.0;
    std::array<std::optional<ComponentState>, StarterFrameSlotCount> slots{};
    std::optional<ComponentState> pdu;
    OrbitalState lastState{};
    double lostAtTimeSeconds = 0.0;
};

// Read-only station summary derived from a lost record and campaign time.
// Recoverable pieces count the recorded slot components and PDU; frame
// materials remain a separate salvage object.
struct LostSatelliteSummary final {
    std::string originalId;
    std::string name;
    FrameVariant frameVariant = FrameVariant::StandardMetal;
    double timeSinceLossSeconds = 0.0;
    Vector2 lastKnownPositionKm{};
    double lastKnownRadiusKm = 0.0;
    std::size_t recoverablePieceCount = 0;
};

// One salvage object for a lost-satellite part or its frame materials.
struct LostSalvageObject final {
    std::uint64_t debrisId = 0;
    std::string name;
    OrbitalState state{};
    std::vector<SalvageYield> passYields;
};

// Builds deterministic salvage objects for a lost satellite at campaign time
// `nowSeconds`. Delay degrades parts (CPU faster), separates them by drift,
// and keeps every part recoverable as ordinary space junk (D-083 to D-085).
[[nodiscard]] std::vector<LostSalvageObject> lostSatelliteSalvageObjects(
    const LostSatelliteRecord &record,
    double nowSeconds,
    std::uint64_t firstDebrisId = 2100);

// In-flight emergency repair usage tracker: one repair per slot component per
// flight (D-105, D-116). The fixed PDU is station-repair only (D-131).
// Reset on every deployment.
struct EmergencyRepairTracker final {
    std::array<bool, StarterFrameSlotCount> slotUsed{};

    void reset() noexcept
    {
        slotUsed.fill(false);
    }
};

// Persistent base campaign state: unlimited base storage, unlimited hangar,
// active satellite, and the provisional base drain.
class BaseCampaign final {
public:
    BaseCampaign();

    // Factory reset (D-074): clears all progress and creates the starter
    // satellite. One automatic save plus one backup snapshot is a D-118
    // storage policy handled by the save layer, not by this class.
    void newRun();

    [[nodiscard]] BaseStorage &storage() noexcept;
    [[nodiscard]] const BaseStorage &storage() const noexcept;
    [[nodiscard]] std::vector<HangarSatellite> &hangar() noexcept;
    [[nodiscard]] const std::vector<HangarSatellite> &hangar() const noexcept;

    [[nodiscard]] std::size_t activeSatelliteIndex() const noexcept;
    [[nodiscard]] bool setActiveSatellite(std::size_t index) noexcept;
    [[nodiscard]] HangarSatellite *activeSatellite() noexcept;
    [[nodiscard]] const HangarSatellite *activeSatellite() const noexcept;

    // Automatic cargo unload on arrival (D-075): all materials and loose
    // components leave the CargoHold and enter unlimited base storage.
    [[nodiscard]] bool unloadCargo(CargoHold &cargo);

    // Construction (D-097, D-108, D-113): spend the starter-frame recipe
    // materials and add an empty satellite to the hangar.
    [[nodiscard]] std::optional<std::size_t> buildSatellite(
        FrameVariant variant,
        std::string name,
        std::string *error = nullptr);

    // Typed-slot installation from base storage (D-091). Fails without change
    // for a wrong slot type, an occupied slot, or an invalid index.
    [[nodiscard]] bool installComponentFromStorage(
        std::size_t satelliteIndex,
        std::size_t slotIndex,
        std::size_t componentIndex,
        std::string *error = nullptr);

    [[nodiscard]] bool removeComponentToStorage(
        std::size_t satelliteIndex,
        std::size_t slotIndex,
        std::string *error = nullptr);

    // Dismantling (D-120): every installed part returns to storage, plus the
    // provisional frame-material recovery share. Refuses to remove the last
    // satellite in the hangar.
    [[nodiscard]] bool dismantleSatellite(
        std::size_t satelliteIndex,
        std::string *error = nullptr);

    // Expedition preparation (D-106, D-109): base kit plus a charge per
    // filled slot. Launch consumes the kit from base storage.
    [[nodiscard]] bool canPrepareExpedition(
        const HangarSatellite &satellite) const noexcept;
    [[nodiscard]] bool consumePreparationKit(
        const HangarSatellite &satellite) noexcept;

    // Station repairs (D-110, D-121): instant actions on installed parts.
    // The player chooses small or large. A component at 0% condition is
    // destroyed and must be replaced (D-127).
    [[nodiscard]] bool repairFrame(
        std::size_t satelliteIndex,
        RepairSize size,
        std::string *error = nullptr);
    [[nodiscard]] bool repairPdu(
        std::size_t satelliteIndex,
        RepairSize size,
        std::string *error = nullptr);
    [[nodiscard]] bool repairSlotComponent(
        std::size_t satelliteIndex,
        std::size_t slotIndex,
        RepairSize size,
        std::string *error = nullptr);

    // Station repair plans for the menu. They report the same cost, material
    // list, and stock as the repair actions without changing the campaign.
    [[nodiscard]] RepairQuote quoteFrameRepair(
        std::size_t satelliteIndex,
        RepairSize size) const;
    [[nodiscard]] RepairQuote quotePduRepair(
        std::size_t satelliteIndex,
        RepairSize size) const;
    [[nodiscard]] RepairQuote quoteSlotRepair(
        std::size_t satelliteIndex,
        std::size_t slotIndex,
        RepairSize size) const;

    // Replacement path for a destroyed fixed PDU: build a spare PDU from a
    // provisional recipe, then install it into a satellite whose PDU is gone.
    [[nodiscard]] bool buildSparePdu(std::string *error = nullptr);
    [[nodiscard]] bool installReplacementPdu(
        std::size_t satelliteIndex,
        std::string *error = nullptr);

    // Emergency in-flight repair (D-105, D-116): once per component per
    // flight, small gain, loose onboard stock only. The frame is excluded.
    [[nodiscard]] bool emergencyRepairSlotComponent(
        HangarSatellite &satellite,
        std::size_t slotIndex,
        CargoHold &cargo,
        EmergencyRepairTracker &tracker,
        std::string *error = nullptr);
    // Damage. A component that reaches 0% condition is destroyed (D-127).
    // A collision splits its damage between the frame and the installed parts
    // (D-129). The installed-part share goes equally to each installed slot
    // part and the fixed PDU; empty slots take no share.
    [[nodiscard]] CollisionDamageResult applyCollisionDamage(
        HangarSatellite &satellite,
        double relativeSpeedKmPerS) noexcept;
    [[nodiscard]] DamageResult damageSlotComponent(
        HangarSatellite &satellite,
        std::size_t slotIndex,
        double conditionLoss);
    [[nodiscard]] DamageResult damagePdu(
        HangarSatellite &satellite,
        double conditionLoss);

    [[nodiscard]] BasePowerState &basePower() noexcept;
    [[nodiscard]] const BasePowerState &basePower() const noexcept;

    // Campaign simulation time keeps running during flights so lost-satellite
    // age, degradation, and drift can be measured between expeditions.
    void advanceTime(double simulationSeconds) noexcept;
    [[nodiscard]] double timeSeconds() const noexcept;

    // Lost-satellite recovery (D-083, D-084, D-085): the active satellite is
    // lost and its parts become debris that can be recovered by normal
    // salvage passes. A longer delay causes drift and degradation.
    [[nodiscard]] bool loseActiveSatellite(const OrbitalState &lastState);
    [[nodiscard]] const std::vector<LostSatelliteRecord> &lostSatellites() const noexcept;
    [[nodiscard]] std::vector<LostSatelliteSummary> lostSatelliteSummaries() const;
    [[nodiscard]] bool removeLostSatellite(std::size_t index) noexcept;

private:
    friend std::string serializeCampaign(const BaseCampaign &campaign);
    friend bool deserializeCampaign(const std::string &text, BaseCampaign &campaign) noexcept;

    void resetToStarterState();

    BaseStorage storage_;
    std::vector<HangarSatellite> hangar_;
    std::size_t activeSatelliteIndex_ = 0;
    BasePowerState basePower_;
    std::vector<LostSatelliteRecord> lostSatellites_;
    double campaignTimeSeconds_ = 0.0;
    std::size_t nextSatelliteNumber_ = 1;
};

// One automatic save plus one backup snapshot (D-118). The text format is a
// provisional, versioned, line-based format; the app layer handles files and
// snapshot rotation.
[[nodiscard]] std::string serializeCampaign(const BaseCampaign &campaign);
[[nodiscard]] bool deserializeCampaign(const std::string &text, BaseCampaign &campaign) noexcept;

} // namespace orbit::core
