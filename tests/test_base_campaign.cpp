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

    // Clear the provisional starter stock so the recipe checks start empty.
    require(campaign.storage().removeMaterial(CargoMaterial::OrdinaryMetal,
                campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal)),
            "ordinary metal is cleared for the recipe test");
    require(campaign.storage().removeMaterial(CargoMaterial::ScrapMetal,
                campaign.storage().materialMassKg(CargoMaterial::ScrapMetal)),
            "scrap metal is cleared for the recipe test");

    require(!campaign.buildSatellite(FrameVariant::StandardMetal, "EMPTY", &error).has_value(),
            "an empty base storage cannot build a frame");
    require(campaign.hangar().size() == 1, "failed construction adds nothing");

    require(campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 50.0),
            "ordinary metal is stored");
    require(campaign.storage().addMaterial(CargoMaterial::ScrapMetal, 30.0),
            "scrap metal is stored");

    const double ordinaryBeforeStandard =
        campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal);
    const auto standardIndex =
        campaign.buildSatellite(FrameVariant::StandardMetal, "SECOND", &error);
    require(standardIndex.has_value(), "a standard metal frame can be built");
    require(campaign.hangar().size() == 2, "the new satellite is in the hangar");
    require(near(campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal),
                 ordinaryBeforeStandard - 30.0),
            "the standard frame recipe consumes 30 kg ordinary metal");
    const HangarSatellite &built = campaign.hangar()[*standardIndex];
    require(!built.isLaunchReady(), "a new frame has empty slots");
    require(built.filledSlotCount() == 0, "all eight slots start empty");
    require(built.pdu.has_value(), "the new frame includes the fixed PDU fitting");
    require(near(built.frameCondition, 1.0), "standard frame starts at full condition");

    const double ordinaryBeforeScrap =
        campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal);
    const double scrapBeforeScrap =
        campaign.storage().materialMassKg(CargoMaterial::ScrapMetal);
    const auto scrapIndex =
        campaign.buildSatellite(FrameVariant::ScrapMix, "THIRD", &error);
    require(scrapIndex.has_value(), "a scrap mix frame can be built");
    require(near(campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal),
                 ordinaryBeforeScrap - 10.0),
            "the scrap frame consumes 10 kg ordinary metal");
    require(near(campaign.storage().materialMassKg(CargoMaterial::ScrapMetal),
                 scrapBeforeScrap - 22.0),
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

    const CollisionDamageSplit zeroSplit =
        collisionDamageSplit(0.0, FrameVariant::StandardMetal);
    require(near(zeroSplit.frameLoss, 0.0)
                && near(zeroSplit.installedPartsTotal, 0.0),
            "zero relative speed causes no split damage");

    const CollisionDamageSplit reference =
        collisionDamageSplit(2.0, FrameVariant::StandardMetal);
    require(near(reference.frameLoss,
                 provisional::CollisionDamageAtReferenceSpeed
                     * provisional::CollisionFrameShare),
            "the frame takes its fixed share of the reference hit");
    require(near(reference.installedPartsTotal,
                 provisional::CollisionDamageAtReferenceSpeed
                     * provisional::CollisionInstalledPartsShare),
            "installed parts take their fixed share of the reference hit");
    require(near(reference.frameLoss + reference.installedPartsTotal,
                 provisional::CollisionDamageAtReferenceSpeed),
            "the collision split adds up to the full hit");

    const double slow = collisionConditionLoss(1.0, FrameVariant::StandardMetal);
    const double fast = collisionConditionLoss(2.0, FrameVariant::StandardMetal);
    require(fast > slow && slow > 0.0, "faster impacts cause more damage");

    const CollisionDamageSplit standard =
        collisionDamageSplit(2.0, FrameVariant::StandardMetal);
    const CollisionDamageSplit scrap =
        collisionDamageSplit(2.0, FrameVariant::ScrapMix);
    require(scrap.frameLoss > standard.frameLoss,
            "the scrap mix frame takes more impact damage");
    require(near(scrap.installedPartsTotal, standard.installedPartsTotal),
            "the scrap-mix multiplier applies to the frame share only");

    // A collision splits its damage across the frame, the eight slot parts,
    // and the fixed PDU (D-129).
    BaseCampaign campaign;
    HangarSatellite &satellite = *campaign.activeSatellite();
    const double frameBefore = satellite.frameCondition;
    const CollisionDamageResult result =
        campaign.applyCollisionDamage(satellite, 2.0);
    require(near(result.frameLoss, standard.frameLoss),
            "the frame takes its share of the hit");
    require(near(satellite.frameCondition, frameBefore - standard.frameLoss),
            "frame condition drops by the frame share");
    require(result.damagedParts == 9,
            "all eight slot parts and the PDU take the installed-part share");
    const double expectedPerPart = standard.installedPartsTotal / 9.0;
    require(near(result.installedPartLossPerPart, expectedPerPart),
            "the installed-part share is split equally");
    require(near(satellite.slots[0]->condition, 1.0 - expectedPerPart),
            "a slot part loses its equal share");
    require(near(satellite.pdu->condition, 1.0 - expectedPerPart),
            "the fixed PDU loses its equal share");
    require(result.destroyedParts == 0, "a reference hit destroys no parts");
    require(satellite.isLaunchReady(), "a lightly damaged satellite can still launch");

    // Empty slots take no share: with two slot parts and no PDU, the share is
    // split over the two installed parts only.
    HangarSatellite partial = createEmptySatellite(
        FrameVariant::StandardMetal, "partial", "PARTIAL");
    partial.pdu.reset();
    partial.slots[0] = part("partial-cpu", ComponentFamily::Cpu);
    partial.slots[1] = part("partial-thruster", ComponentFamily::Thruster);
    const CollisionDamageResult partialResult =
        campaign.applyCollisionDamage(partial, 2.0);
    require(partialResult.damagedParts == 2,
            "empty slots take no collision share");
    require(!partial.slots[2].has_value(), "an empty slot stays empty");
    require(near(partial.slots[0]->condition,
                 1.0 - standard.installedPartsTotal / 2.0),
            "the installed-part share is split over the installed parts only");

    // A part that reaches 0% condition is destroyed (D-127) and named.
    HangarSatellite fragile = createStarterSatellite();
    for (auto &slot : fragile.slots) {
        slot->condition = 0.001;
    }
    fragile.pdu->condition = 0.001;
    const CollisionDamageResult destroyed =
        campaign.applyCollisionDamage(fragile, 2.0);
    require(destroyed.destroyedParts == 9,
            "a collision can destroy every installed part");
    require(destroyed.destroyedPartNames.size() == 9,
            "destroyed parts are reported by name");
    require(!fragile.slots[0].has_value() && !fragile.pdu.has_value(),
            "destroyed parts leave their slots");

    // A severe collision is capped at the remaining frame condition.
    HangarSatellite heavy = createStarterSatellite();
    heavy.frameCondition = 0.05;
    const CollisionDamageResult heavyResult =
        campaign.applyCollisionDamage(heavy, 100.0);
    require(near(heavyResult.frameLoss, 0.05),
            "a severe collision is capped at the remaining frame condition");
    require(near(heavy.frameCondition, 0.0), "frame condition cannot go below zero");
    require(!heavy.isLaunchReady(), "a destroyed frame cannot launch");
}

void testCargoUnloadAndPreparationKit()
{
    BaseCampaign campaign;
    CargoHold cargo(20.0);
    require(cargo.addMaterial(CargoMaterial::ScrapMetal, 2.5), "cargo holds scrap");
    require(cargo.addMaterial(CargoMaterial::Electronics, 1.0), "cargo holds electronics");
    require(cargo.addComponent(part("recovered-cpu", ComponentFamily::Cpu)),
            "cargo holds a component");

    const double scrapBeforeUnload =
        campaign.storage().materialMassKg(CargoMaterial::ScrapMetal);
    const double electronicsBeforeUnload =
        campaign.storage().materialMassKg(CargoMaterial::Electronics);
    require(campaign.unloadCargo(cargo), "cargo unloads on arrival");
    require(cargo.totalMassKg() == 0.0, "onboard cargo is empty after unload");
    require(near(campaign.storage().materialMassKg(CargoMaterial::ScrapMetal),
                 scrapBeforeUnload + 2.5),
            "scrap is in base storage");
    require(near(campaign.storage().materialMassKg(CargoMaterial::Electronics),
                 electronicsBeforeUnload + 1.0),
            "electronics are in base storage");
    require(campaign.storage().components().size() == 1,
            "recovered components are in base storage");

    const HangarSatellite &starter = campaign.hangar()[0];
    const auto kit = preparationKit(starter.filledSlotCount());
    require(kit.size() == 2, "the preparation kit has a base goods list");
    require(near(kit[0].massKg, 1.0 + 0.5 * 8.0),
            "kit scrap metal is base plus per filled slot");
    require(near(kit[1].massKg, 1.0), "kit electronics is the base amount");

    // Starter base stock covers the starter kit.
    require(campaign.canPrepareExpedition(starter),
            "starter base stock covers the starter kit");
    const double beforeScrap = campaign.storage().materialMassKg(CargoMaterial::ScrapMetal);
    const double beforeElectronics = campaign.storage().materialMassKg(CargoMaterial::Electronics);
    require(campaign.consumePreparationKit(starter), "preparation consumes the kit");
    require(near(campaign.storage().materialMassKg(CargoMaterial::ScrapMetal),
                 beforeScrap - 5.0),
            "the kit consumes its scrap metal");
    require(near(campaign.storage().materialMassKg(CargoMaterial::Electronics),
                 beforeElectronics - 1.0),
            "the kit consumes its electronics");

    // A kit that base storage cannot cover fails without change.
    HangarSatellite expensive = starter;
    expensive.frameVariant = FrameVariant::StandardMetal;
    BaseCampaign shortCampaign;
    const double scrapNow =
        shortCampaign.storage().materialMassKg(CargoMaterial::ScrapMetal);
    require(shortCampaign.storage().removeMaterial(CargoMaterial::ScrapMetal, scrapNow - 2.0),
            "scrap stock is reduced below the kit requirement");
    require(!shortCampaign.canPrepareExpedition(expensive),
            "base storage is too small for the kit");
    require(!shortCampaign.consumePreparationKit(expensive),
            "consuming a short kit fails");
    require(near(shortCampaign.storage().materialMassKg(CargoMaterial::ScrapMetal), 2.0),
            "a failed kit leaves storage unchanged");

    // Fewer filled slots mean a smaller kit.
    HangarSatellite partial = createStarterSatellite("sat-x");
    partial.slots[5].reset();
    require(near(preparationKit(partial.filledSlotCount())[0].massKg, 1.0 + 0.5 * 7.0),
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

    // Clear the provisional starter stock so the repair tests set up their own.
    for (const CargoMaterial material : {
             CargoMaterial::ScrapMetal,
             CargoMaterial::Electronics,
             CargoMaterial::OrdinaryMetal,
             CargoMaterial::MetalSheeting,
             CargoMaterial::Cables,
             CargoMaterial::Insulation}) {
        const double mass = campaign.storage().materialMassKg(material);
        if (mass > 0.0) {
            require(campaign.storage().removeMaterial(material, mass),
                    "starter stock is cleared for the repair test");
        }
    }

    // Frame repair: small and large gains, metal sheeting only, capped at max.
    campaign.activeSatellite()->frameCondition = 0.40;
    require(!campaign.repairFrame(0, RepairSize::Small, &error),
            "frame repair fails without metal sheeting");
    require(near(campaign.activeSatellite()->frameCondition, 0.40),
            "failed repair leaves condition unchanged");

    require(campaign.storage().addMaterial(CargoMaterial::MetalSheeting, 20.0),
            "metal sheeting is stored");
    const double sheetingBefore =
        campaign.storage().materialMassKg(CargoMaterial::MetalSheeting);
    require(campaign.repairFrame(0, RepairSize::Small, &error),
            "a small frame repair succeeds");
    require(near(campaign.activeSatellite()->frameCondition, 0.60),
            "a small repair restores 0.20 condition");
    const double sheetingAfterSmall =
        campaign.storage().materialMassKg(CargoMaterial::MetalSheeting);
    require(sheetingAfterSmall < sheetingBefore, "frame repair consumes metal sheeting");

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

    // Frame and fixed PDU are excluded: the frame cannot be repaired in
    // flight, and the PDU is station-repair only (D-131). Station PDU repair
    // is covered in testStationRepairs.
    require(satellite.pdu.has_value() && near(satellite.pdu->condition, 1.0),
            "emergency slot repair leaves the fixed PDU untouched");
}

void testConditionWarningsAndFailureRule()
{
    require(conditionWarningLevel(1.0) == 0,
            "full condition is above the warning bands");
    require(conditionWarningLevel(0.81) == 0, "above 80% has no warning");
    require(conditionWarningLevel(0.80) == 1, "80% or below is the first warning");
    require(conditionWarningLevel(0.65) == 1,
            "between 80% and 50% stays in the first band");
    require(conditionWarningLevel(0.50) == 2, "50% or below is the second warning");
    require(conditionWarningLevel(0.31) == 2,
            "between 50% and 30% stays in the second band");
    require(conditionWarningLevel(0.30) == 3, "30% or below is the third warning");
    require(conditionWarningLevel(0.05) == 3, "below 30% stays in the third band");
    require(conditionWarningLevel(std::numeric_limits<double>::quiet_NaN()) == 0,
            "non-finite condition has no warning");
    require(conditionStatusLabel(1.0) == "OPERATIONAL",
            "full condition is labelled operational");
    require(conditionStatusLabel(0.80) == "DAMAGED",
            "the 80% warning band is labelled damaged");
    require(conditionStatusLabel(0.50) == "SEVERELY DAMAGED",
            "the 50% warning band is labelled severely damaged");
    require(conditionStatusLabel(0.30) == "CRITICAL",
            "the 30% warning band is labelled critical");
    require(conditionStatusLabel(0.0) == "DESTROYED",
            "zero condition is labelled destroyed");
    require(conditionStatusLabel(std::numeric_limits<double>::quiet_NaN())
                == "UNKNOWN",
            "non-finite condition is not presented as healthy");

    HangarSatellite satellite = createStarterSatellite();
    require(!allInstalledComponentsBelowFailureCondition(satellite),
            "a full satellite does not meet the failure rule");
    for (auto &slot : satellite.slots) {
        slot->condition = 0.09;
    }
    satellite.pdu->condition = 0.09;
    require(allInstalledComponentsBelowFailureCondition(satellite),
            "all slot parts and the PDU below 10% meet the failure rule");

    satellite.pdu->condition = 0.10;
    require(!allInstalledComponentsBelowFailureCondition(satellite),
            "a PDU at exactly 10% is not below 10%");
    satellite.pdu->condition = 0.09;
    satellite.slots[3]->condition = 0.10;
    require(!allInstalledComponentsBelowFailureCondition(satellite),
            "one slot part at exactly 10% is not below 10%");
    satellite.slots[3].reset();
    require(allInstalledComponentsBelowFailureCondition(satellite),
            "an empty slot counts as below 10%");
    satellite.pdu.reset();
    require(allInstalledComponentsBelowFailureCondition(satellite),
            "a missing PDU counts as below 10%");

    // The frame is not part of this check; it has its own 0% loss rule.
    HangarSatellite healthyParts = createStarterSatellite();
    healthyParts.frameCondition = 0.0;
    require(!allInstalledComponentsBelowFailureCondition(healthyParts),
            "the frame condition does not trigger the all-components rule");
    satellite.pdu = makeStarterComponent(StarterPduDefinitionId);
    satellite.pdu->condition = 0.06;
    for (auto &slot : satellite.slots) {
        if (slot.has_value()) {
            slot->condition = 0.06;
        }
    }
    satellite.frameCondition = 1.0;
    require(allInstalledComponentsBelowFailureCondition(satellite),
            "the all-components rule ignores a healthy frame");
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

void testSparePduReplacement()
{
    BaseCampaign campaign;
    HangarSatellite &satellite = *campaign.activeSatellite();
    std::string error;

    require(campaign.damagePdu(satellite, 2.0) == DamageResult::Destroyed,
            "the fixed PDU is destroyed at zero condition");
    require(!satellite.pdu.has_value(), "the destroyed PDU is removed");
    require(!campaign.repairPdu(0, RepairSize::Small, &error),
            "a destroyed PDU cannot be repaired");
    require(!satellite.isLaunchReady(), "a satellite without a PDU is not launch ready");

    require(!campaign.installReplacementPdu(0, &error),
            "no replacement PDU is installed without a spare");
    require(!campaign.buildSparePdu(&error) == false,
            "a spare PDU can be built from starter stock");
    require(campaign.storage().components().size() == 1,
            "the spare PDU is stored as a component");

    const double ordinaryBefore =
        campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal);
    const double electronicsBefore =
        campaign.storage().materialMassKg(CargoMaterial::Electronics);
    require(campaign.buildSparePdu(&error), "a second spare PDU can be built");
    require(near(campaign.storage().materialMassKg(CargoMaterial::OrdinaryMetal),
                 ordinaryBefore - 4.0),
            "the spare PDU recipe consumes 4 kg ordinary metal");
    require(near(campaign.storage().materialMassKg(CargoMaterial::Electronics),
                 electronicsBefore - 1.0),
            "the spare PDU recipe consumes 1 kg electronics");
    require(campaign.storage().components().size() == 2,
            "both spare PDUs are in storage");

    require(campaign.installReplacementPdu(0, &error),
            "a spare PDU installs into the empty PDU fitting");
    require(campaign.activeSatellite()->pdu.has_value(),
            "the satellite has a PDU again");
    require(near(campaign.activeSatellite()->pdu->condition, 1.0),
            "the replacement PDU is at full condition");
    require(campaign.activeSatellite()->isLaunchReady(),
            "the satellite is launch ready again");
    require(campaign.storage().components().size() == 1,
            "the installed spare leaves storage");
    require(!campaign.installReplacementPdu(0, &error),
            "an existing PDU is not replaced");

    // Building a spare PDU needs materials.
    BaseCampaign poor;
    const double ordinary = poor.storage().materialMassKg(CargoMaterial::OrdinaryMetal);
    require(poor.storage().removeMaterial(CargoMaterial::OrdinaryMetal, ordinary),
            "ordinary metal is removed for the short-stock test");
    require(!poor.buildSparePdu(&error), "a spare PDU needs its materials");
    require(poor.storage().components().empty(),
            "failed spare PDU construction stores nothing");
}

void testStationOrbitAndDockingTiming()
{
    const Vector2 start = prototypeStationPositionKm(0.0);
    const double radius = std::hypot(start.x, start.y);
    require(near(radius, provisional::StationOrbitRadiusKm),
            "the station starts on its circular orbit");
    require(!isInsideStationRadius({7000.0, 0.0}, start),
            "the satellite does not start inside the station radius");

    const double mu =
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2;
    OrbitalState satellite{{7000.0, 0.0}, {0.0, std::sqrt(mu / 7000.0)}};
    OrbitalSimulation simulation;
    const double dt = 1.0 / 120.0;
    double t = 0.0;
    double firstDockingTime = -1.0;
    while (t < 8000.0 && firstDockingTime < 0.0) {
        require(simulation.advance(satellite, {0.0, 0.0}, dt),
                "satellite integration succeeds for the docking check");
        t += dt;
        if (isInsideStationRadius(
                satellite.positionKm, prototypeStationPositionKm(t))) {
            firstDockingTime = t;
        }
    }
    require(firstDockingTime > 3600.0,
            "a coasting satellite does not dock during the first real seconds of flight");
    require(firstDockingTime < 8000.0,
            "a coasting satellite reaches the station radius within a little over one orbit");

    require(!isInsideStationRadius(
                {7000.0, 0.0}, prototypeStationPositionKm(500.0)),
            "the satellite is far from the station early in the flight");
}

void testLostSatelliteSalvageAndDegradation()
{
    BaseCampaign campaign;
    HangarSatellite saved = *campaign.activeSatellite();
    saved.slots[2]->condition = 0.80; // CPU
    saved.slots[3]->condition = 0.90; // solar panel
    *campaign.activeSatellite() = saved;

    const double mu =
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2;
    const OrbitalState lastState{{7000.0, 0.0}, {0.0, std::sqrt(mu / 7000.0)}};
    campaign.advanceTime(500.0);
    require(near(campaign.timeSeconds(), 500.0), "campaign time advances");
    require(campaign.loseActiveSatellite(lastState), "the active satellite can be lost");
    require(campaign.hangar().empty(), "the lost satellite leaves the hangar");
    require(campaign.activeSatellite() == nullptr,
            "an empty hangar has no active satellite");
    require(campaign.lostSatellites().size() == 1,
            "the lost satellite is recorded for recovery");
    auto summaries = campaign.lostSatelliteSummaries();
    require(summaries.size() == 1 && summaries[0].name == "JANITOR-1",
            "the read-only lost-satellite summary exposes recorded identity");
    require(summaries[0].frameVariant == FrameVariant::StandardMetal,
            "the summary keeps the recorded frame variant");
    require(near(summaries[0].timeSinceLossSeconds, 0.0)
                && near(summaries[0].lastKnownPositionKm.x, 7000.0)
                && near(summaries[0].lastKnownRadiusKm, 7000.0),
            "the summary exposes loss age and last-known orbit from the record");
    require(summaries[0].recoverablePieceCount == 9,
            "recoverable piece count includes present slot parts and PDU");

    const auto immediate = lostSatelliteSalvageObjects(
        campaign.lostSatellites()[0], campaign.timeSeconds());
    require(immediate.size() == 10,
            "a lost satellite makes eight part pieces, the PDU, and frame debris");
    require(immediate[0].passYields.size() == 1
                && immediate[0].passYields[0].component.has_value(),
            "each lost part is recovered by one salvage pass");

    // Two hours later the pieces degrade and drift farther apart.
    const double laterTime = campaign.timeSeconds() + 2.0 * 3600.0;
    const auto later = lostSatelliteSalvageObjects(
        campaign.lostSatellites()[0], laterTime);
    require(later.size() == immediate.size(),
            "delay does not change the recovered pieces");

    const auto &cpuNow = *immediate[2].passYields[0].component;
    const auto &cpuLater = *later[2].passYields[0].component;
    const auto &solarNow = *immediate[3].passYields[0].component;
    const auto &solarLater = *later[3].passYields[0].component;
    require(cpuLater.condition < cpuNow.condition,
            "a delayed CPU loses more condition");
    require(solarLater.condition < solarNow.condition,
            "a delayed solar panel loses condition");
    require((cpuNow.condition - cpuLater.condition)
                > (solarNow.condition - solarLater.condition),
            "the CPU degrades faster in the cold than other parts");
    require(cpuLater.condition >= provisional::LostMinimumRecoveredCondition,
            "a delayed CPU stays recoverable");
    require(cpuLater.isValid() && solarLater.isValid(),
            "delayed recovered parts remain valid components");

    const double immediateGap = std::hypot(
        immediate[0].state.positionKm.x - immediate[1].state.positionKm.x,
        immediate[0].state.positionKm.y - immediate[1].state.positionKm.y);
    const double laterGap = std::hypot(
        later[0].state.positionKm.x - later[1].state.positionKm.x,
        later[0].state.positionKm.y - later[1].state.positionKm.y);
    require(laterGap > immediateGap,
            "a delayed lost satellite spreads its parts farther apart");
    require(std::hypot(later[0].state.positionKm.x, later[0].state.positionKm.y) > 6500.0,
            "lost pieces stay on a high orbit around Earth");

    // Recover every piece through normal salvage passes into a large cargo hold.
    SalvageField field;
    for (const LostSalvageObject &object : later) {
        SalvageObjectDefinition definition;
        definition.name = object.name;
        definition.sizeClass = DebrisSizeClass::Small;
        definition.state = object.state;
        definition.passYields = object.passYields;
        require(field.add(object.debrisId, definition),
                "a lost-satellite piece is added to the salvage field");
    }
    CargoHold cargo(200.0);
    std::vector<SalvageEvent> events;
    for (const LostSalvageObject &object : later) {
        OrbitalState atPiece;
        atPiece.positionKm = object.state.positionKm;
        atPiece.velocityKmPerSecond = object.state.velocityKmPerSecond;
        events.clear();
        require(field.processCapturePasses(atPiece, 400.0, cargo, events),
                "lost-satellite salvage pass succeeds");
    }
    require(cargo.components().size() == later.size() - 1,
            "normal salvage passes recover the lost components and PDU");
    require(cargo.materialMassKg() > 0.0,
            "normal salvage passes recover the frame materials");
    bool recoveredCpu = false;
    for (const ComponentState &part : cargo.components().components()) {
        if (part.family == ComponentFamily::Cpu) {
            recoveredCpu = near(part.condition, cpuLater.condition);
        }
    }
    require(recoveredCpu, "the recovered CPU keeps its degraded condition");

    require(campaign.removeLostSatellite(0), "the lost record is cleared after recovery");
    require(campaign.lostSatellites().empty(), "no lost satellites remain");
    require(!campaign.removeLostSatellite(0), "removing a missing lost record fails");
}

void testLostSatelliteSaveRoundTrip()
{
    BaseCampaign campaign;
    std::string error;
    require(campaign.storage().addMaterial(CargoMaterial::OrdinaryMetal, 60.0),
            "ordinary metal is stored for the loss save test");
    require(campaign.storage().addMaterial(CargoMaterial::ScrapMetal, 30.0),
            "scrap metal is stored for the loss save test");
    const auto built = campaign.buildSatellite(FrameVariant::ScrapMix, "SPARE", &error);
    require(built.has_value(), "a second satellite is built for the loss save test");
    campaign.setActiveSatellite(0);
    require(campaign.activeSatellite()->id == createStarterSatellite().id,
            "the starter satellite is active before the loss");

    HangarSatellite &active = *campaign.activeSatellite();
    active.slots[2]->condition = 0.80; // CPU
    active.slots[3]->condition = 0.90; // solar panel
    active.slots[5].reset();           // empty utility slot
    active.pdu.reset();                // destroyed PDU
    const double mu =
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2;
    const OrbitalState lastState{{7000.0, 0.0}, {0.0, std::sqrt(mu / 7000.0)}};
    campaign.advanceTime(500.0);
    require(campaign.loseActiveSatellite(lastState),
            "the active satellite is lost before saving");
    require(campaign.hangar().size() == 1 && campaign.hangar()[0].name == "SPARE",
            "the second satellite stays in the hangar");
    campaign.advanceTime(3600.0);
    require(near(campaign.lostSatelliteSummaries()[0].timeSinceLossSeconds, 3600.0),
            "summary age advances with campaign simulation time");

    const std::string text = serializeCampaign(campaign);
    require(text.find("LOSSSAT ") != std::string::npos,
            "the save stores lost-satellite records");
    require(text.find("TIME ") != std::string::npos, "the save stores campaign time");

    BaseCampaign loaded;
    require(deserializeCampaign(text, loaded), "a save with lost-satellite debris loads");
    require(serializeCampaign(loaded) == text,
            "a lost-satellite save round trip is stable");
    require(loaded.hangar().size() == 1 && loaded.hangar()[0].name == "SPARE",
            "the remaining hangar satellite is restored");
    require(near(loaded.timeSeconds(), campaign.timeSeconds(), 1e-6),
            "campaign time is restored");
    require(loaded.lostSatellites().size() == 1,
            "the lost-satellite record is restored");
    const auto loadedSummaries = loaded.lostSatelliteSummaries();
    require(loadedSummaries.size() == 1
                && loadedSummaries[0].recoverablePieceCount == 7
                && near(loadedSummaries[0].timeSinceLossSeconds, 3600.0),
            "save/load preserves derived lost-satellite summary values");

    const LostSatelliteRecord &before = campaign.lostSatellites()[0];
    const LostSatelliteRecord &after = loaded.lostSatellites()[0];
    require(after.originalId == before.originalId && after.name == before.name,
            "the lost satellite identity is restored");
    require(after.frameVariant == before.frameVariant,
            "the lost frame variant is restored");
    require(near(after.frameCondition, before.frameCondition),
            "the lost frame condition is restored");
    require(near(after.lostAtTimeSeconds, before.lostAtTimeSeconds),
            "the loss time is restored");
    require(near(after.lastState.positionKm.x, before.lastState.positionKm.x, 1e-6)
                && near(after.lastState.positionKm.y, before.lastState.positionKm.y, 1e-6)
                && near(after.lastState.velocityKmPerSecond.x,
                        before.lastState.velocityKmPerSecond.x, 1e-6)
                && near(after.lastState.velocityKmPerSecond.y,
                        before.lastState.velocityKmPerSecond.y, 1e-6),
            "the lost orbit state is restored");
    require(!after.pdu.has_value(),
            "a destroyed PDU stays missing on the lost record");
    require(!after.slots[5].has_value(), "an empty lost slot stays empty");
    require(after.slots[2].has_value() && near(after.slots[2]->condition, 0.80, 1e-6),
            "the lost CPU keeps its condition");
    require(after.slots[3].has_value() && near(after.slots[3]->condition, 0.90, 1e-6),
            "the lost solar panel keeps its condition");

    // The restored record produces the same delayed debris as the original.
    const double recoveryTime = loaded.timeSeconds() + 2.0 * 3600.0;
    const auto fromSave = lostSatelliteSalvageObjects(after, recoveryTime);
    const auto fromOriginal = lostSatelliteSalvageObjects(before, recoveryTime);
    require(fromSave.size() == fromOriginal.size() && !fromSave.empty(),
            "the restored record makes the same debris pieces");
    require(near(fromSave[2].state.positionKm.x, fromOriginal[2].state.positionKm.x, 1e-6)
                && near(fromSave[2].state.positionKm.y, fromOriginal[2].state.positionKm.y, 1e-6),
            "the restored debris orbit matches the original");
    require(near(fromSave[2].passYields[0].component->condition,
                 fromOriginal[2].passYields[0].component->condition, 1e-6),
            "the restored debris keeps the same delayed degradation");

    // Damaged lost records are rejected, and the target stays unchanged.
    BaseCampaign untouched;
    const std::size_t statePos = text.find("LOSTSTATE ");
    require(statePos != std::string::npos, "the save has a lost orbit line");
    require(!deserializeCampaign(text.substr(0, statePos), untouched),
            "a truncated lost record is rejected");
    std::string badState = text;
    badState.insert(statePos + 10, "abc ");
    require(!deserializeCampaign(badState, untouched),
            "a lost record with a bad orbit state is rejected");
    std::string badSlot = text;
    const std::size_t slotPos = badSlot.find("LOSTSLOT 2 ");
    require(slotPos != std::string::npos, "the save has the lost CPU slot line");
    badSlot.replace(slotPos, 10, "LOSTSLOT 0 ");
    require(!deserializeCampaign(badSlot, untouched),
            "a lost part in an incompatible slot is rejected");
    std::string badTime = text;
    const std::size_t timePos = badTime.find("TIME ");
    badTime.replace(timePos, 5, "TIME -5 ");
    require(!deserializeCampaign(badTime, untouched),
            "a negative campaign time is rejected");
    std::string badLossTime = text;
    const std::size_t lossPos = badLossTime.find("LOSSSAT ");
    const std::size_t lossEnd = badLossTime.find('\n', lossPos);
    require(lossPos != std::string::npos && lossEnd != std::string::npos,
            "the save has a lost satellite line");
    const std::size_t lossTimeSpace = badLossTime.rfind(' ', lossEnd - 1);
    require(lossTimeSpace != std::string::npos && lossTimeSpace > lossPos,
            "the lost record has a loss time field");
    badLossTime.replace(lossTimeSpace + 1, lossEnd - lossTimeSpace - 1, "-5");
    require(!deserializeCampaign(badLossTime, untouched),
            "a negative loss time is rejected");
    require(untouched.hangar().size() == 1 && untouched.lostSatellites().empty(),
            "rejected lost-record saves leave the campaign unchanged");
}

void testSaveParserStrictness()
{
    BaseCampaign campaign;
    campaign.activeSatellite()->pdu.reset();
    require(campaign.buildSatellite(FrameVariant::StandardMetal, "SECOND").has_value(),
            "a second satellite is built for the parser test");
    const std::string text = serializeCampaign(campaign);
    BaseCampaign untouched;

    const std::size_t pduPos = text.find("PDU 0");
    require(pduPos != std::string::npos, "the save has an empty PDU line");
    std::string badPduFlag = text;
    badPduFlag.replace(pduPos, 5, "PDU 2");
    require(!deserializeCampaign(badPduFlag, untouched),
            "a PDU flag other than 0 or 1 is rejected");
    std::string badPduText = text;
    badPduText.replace(pduPos, 5, "PDU x");
    require(!deserializeCampaign(badPduText, untouched),
            "a non-numeric PDU flag is rejected");

    const std::size_t activePos = text.find("ACTIVE 0");
    require(activePos != std::string::npos, "the save has an active satellite line");
    std::string badActive = text;
    badActive.replace(activePos, 8, "ACTIVE x");
    require(!deserializeCampaign(badActive, untouched),
            "a malformed active satellite index is rejected");

    require(untouched.hangar().size() == 1 && untouched.lostSatellites().empty(),
            "rejected saves leave the campaign unchanged");
}

void testRepairQuotesMatchRepairActions()
{
    BaseCampaign campaign;
    std::string error;

    require(near(repairConditionGain(RepairSize::Small), 0.20),
            "a small repair gains 20% condition");
    require(near(repairConditionGain(RepairSize::Large), 0.50),
            "a large repair gains 50% condition");

    require(campaign.quoteFrameRepair(0, RepairSize::Small).status
                == RepairQuoteStatus::AtMaximum,
            "a full frame reports no repair is needed");
    require(campaign.quoteFrameRepair(5, RepairSize::Small).status
                == RepairQuoteStatus::NoSatellite,
            "a missing satellite has no repair quote");

    campaign.activeSatellite()->frameCondition = 0.40;
    const RepairQuote frameQuote = campaign.quoteFrameRepair(0, RepairSize::Small);
    require(frameQuote.status == RepairQuoteStatus::Ready,
            "a damaged frame has a ready repair quote");
    require(near(frameQuote.gain, 0.20), "the frame quote reports the gain");
    require(near(frameQuote.costKg, 0.20 * 12.0),
            "the frame quote uses the metal sheeting rate");
    require(frameQuote.materials.size() == 1
                && frameQuote.materials[0] == CargoMaterial::MetalSheeting,
            "the frame quote lists metal sheeting only");
    require(near(frameQuote.haveKg,
                 campaign.storage().materialMassKg(CargoMaterial::MetalSheeting)),
            "the frame quote reports the available stock");

    const double sheetingBefore =
        campaign.storage().materialMassKg(CargoMaterial::MetalSheeting);
    require(campaign.repairFrame(0, RepairSize::Small, &error),
            "the quoted frame repair succeeds");
    require(near(campaign.activeSatellite()->frameCondition, 0.60),
            "the repair applies exactly the quoted gain");
    require(near(sheetingBefore - campaign.storage().materialMassKg(CargoMaterial::MetalSheeting),
                 frameQuote.costKg),
            "the repair spends exactly the quoted cost");

    // The last point of a partial repair is capped and priced on the real gain.
    campaign.activeSatellite()->slots[0]->condition = 0.90;
    const RepairQuote cappedQuote = campaign.quoteSlotRepair(0, 0, RepairSize::Small);
    require(cappedQuote.status == RepairQuoteStatus::Ready,
            "a damaged component has a ready repair quote");
    require(near(cappedQuote.gain, 0.10), "a small repair caps at full condition");
    require(near(cappedQuote.costKg, 0.10 * 5.0),
            "the component quote uses the general repair rate");
    require(cappedQuote.materials.size() == 2
                && cappedQuote.materials[0] == CargoMaterial::OrdinaryMetal
                && cappedQuote.materials[1] == CargoMaterial::ScrapMetal,
            "a general component quote lists metal in use order");

    campaign.activeSatellite()->slots[6]->condition = 0.80;
    const RepairQuote cableQuote = campaign.quoteSlotRepair(0, 6, RepairSize::Small);
    require(cableQuote.materials.size() == 1
                && cableQuote.materials[0] == CargoMaterial::Cables,
            "a cable repair quote lists loose cables only");
    require(near(cableQuote.costKg, 0.20 * 1.5),
            "the cable quote uses the connection repair rate");

    campaign.activeSatellite()->pdu->condition = 0.70;
    const RepairQuote pduQuote = campaign.quotePduRepair(0, RepairSize::Small);
    require(pduQuote.status == RepairQuoteStatus::Ready,
            "a damaged PDU has a ready repair quote");
    require(near(pduQuote.costKg, 0.20 * 5.0),
            "the PDU quote uses the general repair rate");

    campaign.activeSatellite()->pdu.reset();
    require(campaign.quotePduRepair(0, RepairSize::Small).status
                == RepairQuoteStatus::MissingTarget,
            "a missing PDU reports a missing target");

    campaign.activeSatellite()->slots[1].reset();
    require(campaign.quoteSlotRepair(0, 1, RepairSize::Small).status
                == RepairQuoteStatus::MissingTarget,
            "an empty slot reports a missing target");
    require(campaign.quoteSlotRepair(0, 99, RepairSize::Small).status
                == RepairQuoteStatus::MissingTarget,
            "an invalid slot reports a missing target");

    campaign.activeSatellite()->slots[2]->condition = 0.0;
    require(campaign.quoteSlotRepair(0, 2, RepairSize::Small).status
                == RepairQuoteStatus::Destroyed,
            "a component at zero condition reports destroyed");
}

} // namespace

int main()
{
    testStarterSatelliteIsReadyToFly();
    testTypedSlotsAndLaunchRule();
    testConstructionRecipesAndVariants();
    testCollisionDamageUsesSpeedAndVariant();
    testConditionWarningsAndFailureRule();
    testCargoUnloadAndPreparationKit();
    testDismantlingAndHangar();
    testStationRepairs();
    testRepairQuotesMatchRepairActions();
    testEmergencyInFlightRepair();
    testZeroConditionDestructionAndBaseDrain();
    testStationRadiusAndSaveRoundTrip();
    testSparePduReplacement();
    testStationOrbitAndDockingTiming();
    testLostSatelliteSalvageAndDegradation();
    testLostSatelliteSaveRoundTrip();
    testSaveParserStrictness();

    std::cout << "All Orbit Janitor base campaign tests passed.\n";
    return EXIT_SUCCESS;
}
