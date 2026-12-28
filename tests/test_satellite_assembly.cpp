#include "core/SatelliteAssembly.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

using namespace orbit::core;

namespace {

void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ComponentState component(const char *id, ComponentFamily family, double mass)
{
    return {
        .definitionId = id,
        .family = family,
        .rarityId = "unclassified",
        .quality = 1.0,
        .condition = 1.0,
        .massKg = mass
    };
}

bool near(double actual, double expected)
{
    return std::abs(actual - expected) < 1e-12;
}

void testInstallsDistinctPhysicalInstancesAndTracksMass()
{
    SatelliteAssembly assembly;
    require(assembly.empty(), "new assembly is empty");
    require(assembly.installedCount() == 0, "new assembly count is zero");
    require(near(assembly.installedMassKg(), 0.0), "new assembly mass is zero");

    require(assembly.install(component("cpu-basic", ComponentFamily::Cpu, 2.5)),
            "CPU installs");
    require(assembly.install(component("battery-basic", ComponentFamily::Battery, 4.0)),
            "battery installs");
    require(assembly.install(component("battery-basic", ComponentFamily::Battery, 4.0)),
            "identical second battery installs");
    require(assembly.installedCount() == 3, "three physical instances are retained");
    require(assembly.count(ComponentFamily::Cpu) == 1, "CPU family count is correct");
    require(assembly.count(ComponentFamily::Battery) == 2, "battery family count is correct");
    require(assembly.count(ComponentFamily::Thruster) == 0, "absent family count is zero");
    require(near(assembly.installedMassKg(), 10.5), "installed mass is aggregated");
}

void testRejectsInvalidComponentsWithoutChangingAssembly()
{
    SatelliteAssembly assembly;
    auto invalid = component("invalid", ComponentFamily::Thruster, 0.0);
    require(!assembly.install(invalid), "zero-mass component is rejected");
    require(assembly.empty(), "invalid component is not installed");

    require(assembly.install(component("cpu", ComponentFamily::Cpu, 2.0)),
            "valid component installs");
    invalid.massKg = 3.0;
    invalid.condition = 1.5;
    require(!assembly.install(invalid), "invalid condition is rejected");
    require(assembly.installedCount() == 1, "rejected component does not change count");
    require(near(assembly.installedMassKg(), 2.0), "rejected component does not change mass");
}

void testUninstallsAndReturnsOriginalComponentState()
{
    SatelliteAssembly assembly;
    auto original = component("scoop-rare", ComponentFamily::CollectionScoop, 7.25);
    original.rarityId = "opaque-rarity-42";
    original.quality = 0.73;
    original.condition = 0.41;

    require(assembly.install(original), "component installs");
    const auto removed = assembly.uninstallAt(0);
    require(removed.has_value(), "uninstall returns a component");
    require(removed->definitionId == original.definitionId, "definition ID is preserved");
    require(removed->rarityId == original.rarityId, "rarity ID is preserved");
    require(near(removed->quality, original.quality), "quality is preserved");
    require(near(removed->condition, original.condition), "condition is preserved");
    require(near(removed->massKg, original.massKg), "mass is preserved");
    require(assembly.empty(), "assembly is empty after uninstall");
    require(!assembly.uninstallAt(0).has_value(), "invalid uninstall is rejected");
}

void testTransfersComponentsBetweenInventoryAndAssembly()
{
    SatelliteAssembly assembly;
    ComponentInventory inventory;
    const auto recovered = component("battery-recovered", ComponentFamily::Battery, 4.5);
    require(inventory.add(recovered), "recovered component enters loose inventory");

    require(assembly.installFrom(inventory, 0), "component transfers into assembly");
    require(inventory.empty(), "source inventory no longer owns installed component");
    require(assembly.installedCount() == 1, "assembly owns transferred component");
    require(near(inventory.totalMassKg(), 0.0), "source inventory mass decreases");
    require(near(assembly.installedMassKg(), 4.5), "assembly mass increases");

    require(assembly.uninstallTo(inventory, 0), "component transfers back to inventory");
    require(assembly.empty(), "assembly no longer owns uninstalled component");
    require(inventory.size() == 1, "destination inventory owns returned component");
    require(near(assembly.installedMassKg(), 0.0), "assembly mass decreases");
    require(near(inventory.totalMassKg(), 4.5), "inventory mass increases");
    require(inventory.components()[0].definitionId == recovered.definitionId,
            "component identity survives both transfers");
}

void testFailedTransfersPreserveBothOwners()
{
    const double largeMass = std::numeric_limits<double>::max();

    SatelliteAssembly assembly;
    ComponentInventory inventory;
    require(assembly.install(component("installed-large", ComponentFamily::Battery, largeMass)),
            "large installed component is accepted");
    require(inventory.add(component("recovered-large", ComponentFamily::Thruster, largeMass)),
            "large loose component is accepted");

    require(!assembly.installFrom(inventory, 0), "aggregate mass overflow rejects install");
    require(assembly.installedCount() == 1, "failed install preserves assembly");
    require(inventory.size() == 1, "failed install preserves source inventory");
    require(assembly.installedComponents().components()[0].definitionId == "installed-large",
            "existing installed component is unchanged");
    require(inventory.components()[0].definitionId == "recovered-large",
            "recovered component remains in inventory");

    SatelliteAssembly secondAssembly;
    ComponentInventory fullInventory;
    require(secondAssembly.install(component(
                "outgoing-large", ComponentFamily::Battery, largeMass)),
            "large outgoing component installs");
    require(fullInventory.add(component(
                "existing-large", ComponentFamily::Thruster, largeMass)),
            "large destination inventory component is accepted");

    require(!secondAssembly.uninstallTo(fullInventory, 0),
            "destination mass overflow rejects uninstall transfer");
    require(secondAssembly.installedCount() == 1, "failed uninstall preserves assembly");
    require(fullInventory.size() == 1, "failed uninstall preserves destination inventory");
    require(secondAssembly.installedComponents().components()[0].definitionId == "outgoing-large",
            "component remains installed after failed transfer");
    require(fullInventory.components()[0].definitionId == "existing-large",
            "destination inventory remains unchanged");
}

void testClearResetsInstalledOwnership()
{
    SatelliteAssembly assembly;
    require(assembly.install(component("cpu", ComponentFamily::Cpu, 1.0)),
            "CPU installs before clear");
    require(assembly.install(component("solar", ComponentFamily::SolarPanel, 2.0)),
            "solar panel installs before clear");
    assembly.clear();

    require(assembly.empty(), "clear removes installed components");
    require(assembly.installedCount() == 0, "clear resets count");
    require(near(assembly.installedMassKg(), 0.0), "clear resets mass");
    require(assembly.count(ComponentFamily::Cpu) == 0, "clear resets family counts");
}

} // namespace

int main()
{
    testInstallsDistinctPhysicalInstancesAndTracksMass();
    testRejectsInvalidComponentsWithoutChangingAssembly();
    testUninstallsAndReturnsOriginalComponentState();
    testTransfersComponentsBetweenInventoryAndAssembly();
    testFailedTransfersPreserveBothOwners();
    testClearResetsInstalledOwnership();

    std::cout << "All satellite assembly tests passed.\n";
    return EXIT_SUCCESS;
}
