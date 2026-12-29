#include "core/BaseCampaign.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {

using namespace orbit::core;

void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool near(double a, double b, double tolerance = 1e-9)
{
    return std::abs(a - b) <= tolerance;
}

ComponentState part(const char *id, ComponentFamily family, double condition = 1.0)
{
    return ComponentState{id, family, "common", 0.5, condition, 2.0};
}

void testStarterSatelliteIsReadyToFly()
{
    const HangarSatellite satellite = createStarterSatellite();
    require(satellite.isLaunchReady(), "starter satellite is ready to fly");
    require(satellite.filledSlotCount() == StarterFrameSlotCount,
            "starter satellite fills all eight slots");
    require(satellite.pdu.has_value(), "starter satellite has a fixed PDU");
    require(satellite.frameVariant == FrameVariant::StandardMetal,
            "starter satellite uses the standard metal frame");
    require(near(satellite.frameCondition, 1.0), "starter frame starts at full condition");
    require(satellite.slots[0]->family == ComponentFamily::Thruster,
            "slot 0 is propulsion");
    require(satellite.slots[1]->family == ComponentFamily::FuelTank,
            "slot 1 is fuel");
    require(satellite.slots[2]->family == ComponentFamily::Cpu,
            "slot 2 is computing");
    require(satellite.slots[3]->family == ComponentFamily::SolarPanel,
            "slot 3 is a power slot");
    require(satellite.slots[4]->family == ComponentFamily::Battery,
            "slot 4 is the second power slot");
    require(satellite.slots[5]->family == ComponentFamily::CollectionScoop,
            "slot 5 is utility");
    require(satellite.slots[6]->family == ComponentFamily::Cables,
            "slot 6 is connection");
    require(satellite.slots[7]->family == ComponentFamily::Insulation,
            "slot 7 is protection");
    require(satellite.totalInstalledMassKg() > 0.0, "installed mass is counted");

    BaseCampaign campaign;
    require(campaign.hangar().size() == 1, "new run starts with one satellite");
    require(campaign.activeSatelliteIndex() == 0, "starter satellite is active");
    require(near(campaign.basePower().fraction(), 1.0), "base starts charged");
}

void testTypedSlotsAndLaunchRule()
{
    BaseCampaign campaign;
    require(campaign.storage().addComponent(part("recovered-cpu", ComponentFamily::Cpu)),
            "a recovered CPU is stored");
    require(campaign.storage().addComponent(part("recovered-scoop", ComponentFamily::CollectionScoop)),
            "a recovered scoop is stored");

    std::string error;
    const std::size_t cpuIndex = 0;
    const std::size_t scoopIndex = 1;

    require(!campaign.installComponentFromStorage(0, 0, cpuIndex, &error),
            "a CPU does not fit the propulsion slot");
    require(!error.empty(), "a rejected installation reports a reason");
    require(campaign.storage().components().size() == 2,
            "a rejected installation leaves storage unchanged");

    // Replace the installed thruster with the recovered scoop: still wrong.
    require(campaign.removeComponentToStorage(0, 0, &error),
            "an installed thruster can be removed to storage");
    require(!campaign.activeSatellite()->isLaunchReady(),
            "a satellite with an empty slot is not launch ready");
    require(!campaign.installComponentFromStorage(0, 0, scoopIndex, &error),
            "a scoop does not fit the propulsion slot");

    // Put the recovered scoop into the utility slot.
    require(campaign.removeComponentToStorage(0, 5, &error),
            "the starter scoop can be removed");
    const auto stored = campaign.storage().components().components();
    std::size_t storedScoop = stored.size();
    for (std::size_t i = 0; i < stored.size(); ++i) {
        if (stored[i].definitionId == "recovered-scoop") {
            storedScoop = i;
        }
    }
    require(storedScoop < stored.size(), "the scoop is in storage");
    require(campaign.installComponentFromStorage(0, 5, storedScoop, &error),
            "a scoop fits the utility slot");
    require(!campaign.activeSatellite()->isLaunchReady(),
            "a satellite with one empty slot is still not launch ready");

    const auto storedAgain = campaign.storage().components().components();
    std::size_t storedThruster = storedAgain.size();
    for (std::size_t i = 0; i < storedAgain.size(); ++i) {
        if (storedAgain[i].family == ComponentFamily::Thruster) {
            storedThruster = i;
        }
    }
    require(storedThruster < storedAgain.size(), "the thruster is in storage");
    require(campaign.installComponentFromStorage(0, 0, storedThruster, &error),
            "a thruster fits the propulsion slot");
    require(campaign.activeSatellite()->isLaunchReady(),
            "all eight slots filled makes the satellite launch ready");

    // A frame or PDU cannot be installed into a slot.
    require(campaign.storage().addComponent(part("loose-pdu", ComponentFamily::Pdu)),
            "a loose PDU can exist in storage");
    const std::size_t pduIndex = campaign.storage().components().size() - 1;
    require(campaign.removeComponentToStorage(0, 1, &error),
            "the fuel tank can be removed");
    require(!campaign.installComponentFromStorage(0, 1, pduIndex, &error),
            "a PDU does not fit a typed slot");
    require(!campaign.installComponentFromStorage(0, 1, 999, &error),
            "a missing component index is rejected");
    require(!campaign.installComponentFromStorage(5, 1, 0, &error),
            "a missing satellite index is rejected");
}

void testConstructionRecipesAndVariants()
{
    BaseCampaign campaign;
    std::string error;

    require(!campaign.buildSatellite(FrameVariant::StandardMetal, "EMPTY", &error).has_value(),
            "an empty base storage cannot build a frame");
    require(campaign.hangar().size() == 1, "failed construction adds nothing");

    require(campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 50.0),
            "ordinary metal is stored");
    require(campaign.storage().addMaterial(CargoMaterial::ScrapMetal, 30.0),
            "scrap metal is stored");

    const auto standardIndex =
        campaign.buildSatellite(FrameVariant::StandardMetal, "SECOND", &error);
    require(standardIndex.has_value(), "a standard metal frame can be built");
    require(campaign.hangar().size() == 2, "the new satellite is in the hangar");
    require(near(campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal), 20.0),
            "the standard frame recipe consumes 30 kg ordinary metal");
    const HangarSatellite &built = campaign.hangar()[*standardIndex];
    require(!built.isLaunchReady(), "a new frame has empty slots");
    require(built.filledSlotCount() == 0, "all eight slots start empty");
    require(built.pdu.has_value(), "the new frame includes the fixed PDU fitting");
    require(near(built.frameCondition, 1.0), "standard frame starts at full condition");

    const auto scrapIndex =
        campaign.buildSatellite(FrameVariant::ScrapMix, "THIRD", &error);
    require(scrapIndex.has_value(), "a scrap mix frame can be built");
    require(near(campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal), 10.0),
            "the scrap frame consumes 10 kg ordinary metal");
    require(near(campaign.storage().materialMassKg(CargoMaterial::ScrapMetal), 8.0),
            "the scrap frame consumes 22 kg scrap metal");
    const HangarSatellite &scrap = campaign.hangar()[*scrapIndex];
    require(near(scrap.frameMaxCondition(), 0.80), "scrap mix has a lower maximum condition");
    require(near(scrap.frameCondition, 0.80), "scrap mix starts at its maximum condition");
}

void testCollisionDamageUsesSpeedAndVariant()
{
    require(near(collisionConditionLoss(0.0, FrameVariant::StandardMetal), 0.0),
            "zero relative speed causes no damage");
    require(near(collisionConditionLoss(-3.0, FrameVariant::StandardMetal), 0.0),
            "negative speed is ignored");
    require(near(collisionConditionLoss(std::numeric_limits<double>::quiet_NaN(),
                                        FrameVariant::StandardMetal), 0.0),
            "non-finite speed is ignored");

    const double slow = collisionConditionLoss(5.0, FrameVariant::StandardMetal);
    const double fast = collisionConditionLoss(10.0, FrameVariant::StandardMetal);
    require(fast > slow && slow > 0.0, "faster impacts cause more damage");

    const double standard = collisionConditionLoss(10.0, FrameVariant::StandardMetal);
    const double scrap = collisionConditionLoss(10.0, FrameVariant::ScrapMix);
    require(scrap > standard, "the scrap mix frame takes more impact damage");

    HangarSatellite satellite = createStarterSatellite();
    const double applied = collisionConditionLoss(10.0, FrameVariant::StandardMetal);
    BaseCampaign campaign;
    require(near(campaign.applyCollisionToFrame(satellite, 10.0), applied),
            "collision applies the speed-based loss to the frame");
    require(near(satellite.frameCondition, 1.0 - applied), "frame condition drops");
    require(satellite.isLaunchReady(), "a lightly damaged frame can still launch");

    const double remainingCondition = satellite.frameCondition;
    require(near(campaign.applyCollisionToFrame(satellite, 100.0), remainingCondition),
            "a severe collision is capped at the remaining frame condition");
    require(near(satellite.frameCondition, 0.0), "frame condition cannot go below zero");
    require(!satellite.isLaunchReady(), "a destroyed frame cannot launch");
}

void testCargoUnloadAndPreparationKit()
{
    BaseCampaign campaign;
    CargoHold cargo(20.0);
    require(cargo.addMaterial(CargoMaterial::ScrapMetal, 2.5), "cargo holds scrap");
    require(cargo.addMaterial(CargoMaterial::Electronics, 1.0), "cargo holds electronics");
    require(cargo.addComponent(part("recovered-cpu", ComponentFamily::Cpu)),
            "cargo holds a component");

    require(campaign.unloadCargo(cargo), "cargo unloads on arrival");
    require(cargo.totalMassKg() == 0.0, "onboard cargo is empty after unload");
    require(near(campaign.storage().materialMassKg(CargoMaterial::ScrapMetal), 2.5),
            "scrap is in base storage");
    require(near(campaign.storage().materialMassKg(CargoMaterial::Electronics), 1.0),
            "electronics are in base storage");
    require(campaign.storage().components().size() == 1,
            "recovered components are in base storage");

    const HangarSatellite &starter = campaign.hangar()[0];
    const auto kit = preparationKit(starter.filledSlotCount());
    require(kit.size() == 2, "the preparation kit has a base goods list");
    require(near(kit[0].massKg, 4.0 + 1.0 * 8.0),
            "kit scrap metal is base plus per filled slot");
    require(near(kit[1].massKg, 1.0), "kit electronics is the base amount");

    require(!campaign.canPrepareExpedition(starter),
            "base storage is too small for the starter kit");
    require(!campaign.consumePreparationKit(starter),
            "consuming a short kit fails");

    require(campaign.storage().addMaterial(CargoMaterial::ScrapMetal, 20.0),
            "more scrap is stored");
    require(campaign.canPrepareExpedition(starter),
            "enough base goods allow preparation");
    const double beforeScrap = campaign.storage().materialMassKg(CargoMaterial::ScrapMetal);
    const double beforeElectronics = campaign.storage().materialMassKg(CargoMaterial::Electronics);
    require(campaign.consumePreparationKit(starter), "preparation consumes the kit");
    require(near(campaign.storage().materialMassKg(CargoMaterial::ScrapMetal),
                 beforeScrap - 12.0),
            "the kit consumes its scrap metal");
    require(near(campaign.storage().materialMassKg(CargoMaterial::Electronics),
                 beforeElectronics - 1.0),
            "the kit consumes its electronics");

    // Fewer filled slots mean a smaller kit.
    HangarSatellite partial = createStarterSatellite("sat-x");
    partial.slots[5].reset();
    require(near(preparationKit(partial.filledSlotCount())[0].massKg, 4.0 + 7.0),
            "an empty slot lowers the kit charge");
}

void testDismantlingAndHangar()
{
    BaseCampaign campaign;
    std::string error;
    require(!campaign.dismantleSatellite(0, &error),
            "the last satellite cannot be dismantled");
    require(campaign.hangar().size() == 1, "the last satellite remains");

    require(campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 30.0),
            "frame materials are stored");
    const auto built = campaign.buildSatellite(FrameVariant::StandardMetal, "SPARE", &error);
    require(built.has_value(), "a spare frame is built");
    const std::size_t index = *built;

    // Fill one slot from storage so dismantling can return a part.
    require(campaign.storage().addComponent(part("recovered-cpu", ComponentFamily::Cpu)),
            "a loose CPU is stored");
    const std::size_t storedCountBefore = campaign.storage().components().size();
    require(campaign.installComponentFromStorage(index, 2, storedCountBefore - 1, &error),
            "the CPU fits the computing slot");

    const std::size_t hangarBefore = campaign.hangar().size();
    const double ordinaryBefore = campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal);
    require(campaign.dismantleSatellite(index, &error), "a spare satellite can be dismantled");
    require(campaign.hangar().size() == hangarBefore - 1, "the dismantled satellite is removed");
    require(campaign.storage().components().size() == storedCountBefore + 1,
            "installed parts and the fixed PDU return to storage");
    bool hasPdu = false;
    for (const auto &component : campaign.storage().components().components()) {
        if (component.family == ComponentFamily::Pdu) {
            hasPdu = true;
        }
    }
    require(hasPdu, "the dismantled PDU returns to storage");
    require(near(campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal),
                 ordinaryBefore + 15.0),
            "dismantling recovers half of the standard frame materials");

    // Dismantle the active satellite index edge case.
    require(campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 60.0),
            "extra metal is stored");
    require(campaign.buildSatellite(FrameVariant::StandardMetal, "LAST-SPARE", &error).has_value(),
            "a second spare frame is built");
    require(campaign.buildSatellite(FrameVariant::StandardMetal, "LAST-SPARE-2", &error).has_value(),
            "a third spare frame is built");
    const std::size_t lastIndex = campaign.hangar().size() - 1;
    require(campaign.setActiveSatellite(lastIndex), "any satellite can be active");
    require(campaign.dismantleSatellite(lastIndex, &error),
            "the active spare can be dismantled");
    require(campaign.activeSatelliteIndex() < campaign.hangar().size(),
            "the active index stays valid after dismantling");
}

void testStationRepairs()
{
    BaseCampaign campaign;
    std::string error;

    // Frame repair: small and large gains, metal sheeting only, capped at max.
    campaign.activeSatellite()->frameCondition = 0.40;
    require(!campaign.repairFrame(0, RepairSize::Small, &error),
            "frame repair fails without metal sheeting");
    require(near(campaign.activeSatellite()->frameCondition, 0.40),
            "failed repair leaves condition unchanged");

    require(campaign.storage().addMaterial(CargoMaterial::MetalSheeting, 20.0),
            "metal sheeting is stored");
    require(campaign.repairFrame(0, RepairSize::Small, &error),
            "a small frame repair succeeds");
    require(near(campaign.activeSatellite()->frameCondition, 0.60),
            "a small repair restores 0.20 condition");
    const double sheetingAfterSmall =
        campaign.storage().materialMassKg(CargoMaterial::MetalSheeting);
    require(sheetingAfterSmall < 20.0, "frame repair consumes metal sheeting");

    require(campaign.repairFrame(0, RepairSize::Large, &error),
            "a large frame repair succeeds");
    require(near(campaign.activeSatellite()->frameCondition, 1.0),
            "the condition is capped at the frame maximum");
    const double costLarge =
        campaign.storage().materialMassKg(CargoMaterial::MetalSheeting);
    require(costLarge < sheetingAfterSmall, "large repair consumes more material");

    require(!campaign.repairFrame(0, RepairSize::Small, &error),
            "a full-condition frame cannot be repaired further");

    // Component repair: ordinary metal first, then scrap metal.
    campaign.activeSatellite()->slots[3]->condition = 0.50;
    require(campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 0.5),
            "a little ordinary metal is stored");
    require(campaign.storage().addMaterial(CargoMaterial::ScrapMetal, 10.0),
            "scrap metal is stored");
    const double ordinaryBefore = campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal);
    const double scrapBefore = campaign.storage().materialMassKg(CargoMaterial::ScrapMetal);
    require(campaign.repairSlotComponent(0, 3, RepairSize::Small, &error),
            "a solar panel can be repaired with metal");
    require(near(campaign.activeSatellite()->slots[3]->condition, 0.70),
            "small component repair restores 0.20");
    // Gain 0.20 * 5 kg per full condition = 1.0 kg; 0.5 ordinary + 0.5 scrap.
    require(near(campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal),
                 ordinaryBefore - 0.5),
            "ordinary metal is used first");
    require(near(campaign.storage().materialMassKg(CargoMaterial::ScrapMetal),
                 scrapBefore - 0.5),
            "scrap metal covers the remainder");

    // Cables repair uses loose cables.
    campaign.activeSatellite()->slots[6]->condition = 0.80;
    require(campaign.storage().addMaterial(CargoMaterial::Cables, 1.0),
            "loose cables are stored");
    require(campaign.repairSlotComponent(0, 6, RepairSize::Small, &error),
            "cables can be repaired with loose cables");
    require(near(campaign.activeSatellite()->slots[6]->condition, 1.0),
            "cable repair restores condition");

    // Insulation uses loose insulation.
    campaign.activeSatellite()->slots[7]->condition = 0.90;
    require(!campaign.repairSlotComponent(0, 7, RepairSize::Small, &error),
            "insulation repair fails without loose insulation");
    require(campaign.storage().addMaterial(CargoMaterial::Insulation, 0.5),
            "loose insulation is stored");
    require(campaign.repairSlotComponent(0, 7, RepairSize::Small, &error),
            "insulation can be repaired with loose insulation");

    // PDU repair.
    campaign.activeSatellite()->pdu->condition = 0.70;
    require(campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 5.0),
            "more ordinary metal is stored");
    require(campaign.repairPdu(0, RepairSize::Small, &error), "the fixed PDU can be repaired");
    require(near(campaign.activeSatellite()->pdu->condition, 0.90),
            "small PDU repair restores condition");

    // Scrap mix frames cap at 0.80.
    campaign.storage().addMaterial(CargoMaterial::ScrapMetal, 22.0);
    campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 10.0);
    const auto scrapIndex =
        campaign.buildSatellite(FrameVariant::ScrapMix, "SCRAP", &error);
    require(scrapIndex.has_value(), "a scrap frame is built");
    campaign.hangar()[*scrapIndex].frameCondition = 0.75;
    campaign.storage().addMaterial(CargoMaterial::MetalSheeting, 10.0);
    require(campaign.repairFrame(*scrapIndex, RepairSize::Large, &error),
            "a scrap frame can be repaired");
    require(near(campaign.hangar()[*scrapIndex].frameCondition, 0.80),
            "scrap frame repair caps at its lower maximum condition");

    // Destroyed components must be replaced (D-127).
    campaign.activeSatellite()->slots[0]->condition = 0.30;
    require(!campaign.repairSlotComponent(0, 0, RepairSize::Large, &error) == false,
            "a large repair succeeds from 0.30");
    (void)campaign.damageSlotComponent(*campaign.activeSatellite(), 0, 5.0);
    require(!campaign.activeSatellite()->slots[0].has_value(),
            "a component at 0% condition is destroyed");
    require(!campaign.repairSlotComponent(0, 0, RepairSize::Small, &error),
            "a destroyed component cannot be repaired");
}

void testEmergencyInFlightRepair()
{
    BaseCampaign campaign;
    HangarSatellite &satellite = *campaign.activeSatellite();
    EmergencyRepairTracker tracker;
    CargoHold cargo(20.0);
    std::string error;

    satellite.slots[2]->condition = 0.50; // CPU
    require(!campaign.emergencyRepairSlotComponent(satellite, 2, cargo, tracker, &error),
            "in-flight repair fails without onboard stock");

    // CPU repair uses ordinary or scrap metal: 0.10 gain * 5 kg = 0.5 kg.
    require(cargo.addMaterial(CargoMaterial::ScrapMetal, 1.0), "onboard scrap is stored");
    require(campaign.emergencyRepairSlotComponent(satellite, 2, cargo, tracker, &error),
            "in-flight repair succeeds with onboard stock");
    require(near(satellite.slots[2]->condition, 0.60),
            "in-flight repair gives a small 0.10 gain");
    require(near(cargo.materialMassKg(CargoMaterial::ScrapMetal), 0.5),
            "in-flight repair consumes onboard stock");

    satellite.slots[2]->condition = 0.50;
    require(!campaign.emergencyRepairSlotComponent(satellite, 2, cargo, tracker, &error),
            "the same component cannot be emergency-repaired twice in one flight");
    tracker.reset();
    require(campaign.emergencyRepairSlotComponent(satellite, 2, cargo, tracker, &error),
            "a new flight resets the emergency repair limit");

    // Frame is excluded: there is no emergency frame repair API, and the frame
    // cannot be damaged and repaired through component helpers.
    satellite.pdu->condition = 0.50;
    require(!campaign.emergencyRepairPdu(satellite, cargo, tracker, &error),
            "PDU emergency repair also needs onboard stock");
    require(cargo.addMaterial(CargoMaterial::OrdinaryMetal, 1.0),
            "onboard ordinary metal is stored");
    CargoHold emptyCargo(20.0);
    require(campaign.emergencyRepairPdu(satellite, cargo, tracker, &error),
            "PDU emergency repair succeeds with onboard stock");
    require(tracker.pduUsed, "PDU emergency repair is tracked separately");
    satellite.pdu->condition = 0.50;
    require(!campaign.emergencyRepairPdu(satellite, emptyCargo, tracker, &error),
            "PDU emergency repair is limited to once per flight");
}

void testZeroConditionDestructionAndBaseDrain()
{
    BaseCampaign campaign;
    HangarSatellite &satellite = *campaign.activeSatellite();

    require(campaign.damageSlotComponent(satellite, 1, 0.4) == DamageResult::Damaged,
            "partial damage keeps the component");
    require(near(satellite.slots[1]->condition, 0.6), "damage lowers condition");
    require(campaign.damageSlotComponent(satellite, 1, 0.9) == DamageResult::Destroyed,
            "damage past zero destroys the component");
    require(!satellite.slots[1].has_value(), "the destroyed component leaves its slot");
    require(!satellite.isLaunchReady(), "a satellite missing a component is not launch ready");

    require(campaign.damagePdu(satellite, 0.5) == DamageResult::Damaged,
            "the PDU can be damaged");
    require(campaign.damagePdu(satellite, 0.5) == DamageResult::Destroyed,
            "the PDU is destroyed at zero condition");
    require(!satellite.pdu.has_value(), "a destroyed PDU is removed");

    require(campaign.damageSlotComponent(satellite, 3, 0.0) == DamageResult::None,
            "zero damage does nothing");

    BasePowerState power;
    require(near(power.fraction(), 1.0), "base power starts full");
    require(!power.isWarning(), "full base power has no warning");
    require(!power.advanceSimSeconds(0.0), "zero time does not drain base power");
    require(power.advanceSimSeconds(3600.0), "one simulated hour drains base power");
    require(near(power.chargeUnits, 99.0), "the provisional drain is 1 unit per sim hour");
    require(power.advanceSimSeconds(3600.0 * 80.0), "long time drains base power");
    require(power.isWarning(), "low base power gives a warning");
    require(power.advanceSimSeconds(3600.0 * 100.0), "drain clamps at zero");
    require(power.isDepleted(), "base power reaches zero");
    require(near(power.fraction(), 0.0), "depleted base power is zero fraction");
    power.reset();
    require(near(power.fraction(), 1.0), "base power reset restores charge");
}

void testStationRadiusAndSaveRoundTrip()
{
    require(isInsideStationRadius({100.0, 0.0}, {0.0, 0.0}, 350.0),
            "a point inside the radius is docked");
    require(!isInsideStationRadius({351.0, 0.0}, {0.0, 0.0}, 350.0),
            "a point outside the radius is not docked");
    require(!isInsideStationRadius({0.0, 0.0}, {0.0, 0.0}, 0.0),
            "a zero radius is invalid");

    BaseCampaign campaign;
    std::string error;
    campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 60.0);
    campaign.storage().addMaterial(CargoMaterial::MetalSheeting, 5.0);
    campaign.storage().addMaterial(CargoMaterial::ScrapMetal, 30.0);
    campaign.storage().addMaterial(CargoMaterial::Electronics, 3.0);
    campaign.storage().addMaterial(CargoMaterial::Cables, 2.0);
    campaign.storage().addMaterial(CargoMaterial::Insulation, 2.0);
    campaign.storage().addComponent(part("loose-cpu", ComponentFamily::Cpu, 0.7));
    const auto built = campaign.buildSatellite(FrameVariant::ScrapMix, "SECOND", &error);
    require(built.has_value(), "a second satellite is built for the save test");
    campaign.hangar()[0].frameCondition = 0.55;
    campaign.hangar()[0].slots[2]->condition = 0.35;
    campaign.hangar()[0].pdu.reset();
    campaign.hangar()[*built].slots[0] = part("spare-thruster", ComponentFamily::Thruster, 0.8);
    campaign.setActiveSatellite(*built);
    campaign.basePower().advanceSimSeconds(3600.0 * 10.0);

    const std::string text = serializeCampaign(campaign);
    BaseCampaign loaded;
    require(deserializeCampaign(text, loaded), "a serialized campaign loads");
    require(serializeCampaign(loaded) == text, "round trip is stable");

    require(loaded.hangar().size() == 2, "both satellites are restored");
    require(loaded.activeSatelliteIndex() == 1, "the active satellite is restored");
    require(near(loaded.basePower().chargeUnits, campaign.basePower().chargeUnits),
            "base power is restored");
    require(loaded.hangar()[0].pdu.has_value() == false, "destroyed PDU state is restored");
    require(near(loaded.hangar()[0].frameCondition, 0.55), "frame condition is restored");
    require(near(loaded.hangar()[0].slots[2]->condition, 0.35),
            "component condition is restored");
    require(loaded.hangar()[*built].frameVariant == FrameVariant::ScrapMix,
            "frame variant is restored");
    require(near(loaded.storage().materialMassKg(CargoMaterial::OrdinaryMetal),
                 campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal)),
            "stored materials are restored");
    require(loaded.storage().components().size() == 1,
            "stored components are restored");

    BaseCampaign untouched;
    require(!deserializeCampaign("NOT A SAVE", untouched), "garbage text is rejected");
    require(!deserializeCampaign("ORBIT_CAMPAIGN 1\nNEXT_ID 2\n", untouched),
            "an incomplete save is rejected");
    require(untouched.hangar().size() == 1, "a rejected load leaves the campaign unchanged");

    const std::string truncated = text.substr(0, text.size() / 2);
    require(!deserializeCampaign(truncated, untouched), "a truncated save is rejected");
}

} // namespace

int main()
{
    testStarterSatelliteIsReadyToFly();
    testTypedSlotsAndLaunchRule();
    testConstructionRecipesAndVariants();
    testCollisionDamageUsesSpeedAndVariant();
    testCargoUnloadAndPreparationKit();
    testDismantlingAndHangar();
    testStationRepairs();
    testEmergencyInFlightRepair();
    testZeroConditionDestructionAndBaseDrain();
    testStationRadiusAndSaveRoundTrip();

    std::cout << "All Orbit Janitor base campaign tests passed.\n";
    return EXIT_SUCCESS;
}
