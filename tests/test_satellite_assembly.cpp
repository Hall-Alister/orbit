#include "core/SatelliteAssembly.h"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace orbit::core;

namespace {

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

void installsDistinctPhysicalInstancesAndTracksMass()
{
    SatelliteAssembly assembly;
    assert(assembly.empty());
    assert(assembly.installedCount() == 0);
    assert(near(assembly.installedMassKg(), 0.0));

    const auto cpu = component("cpu-basic", ComponentFamily::Cpu, 2.5);
    const auto battery = component("battery-basic", ComponentFamily::Battery, 4.0);
    const auto secondBattery = component("battery-basic", ComponentFamily::Battery, 4.0);

    assert(assembly.install(cpu));
    assert(assembly.install(battery));
    assert(assembly.install(secondBattery));
    assert(assembly.installedCount() == 3);
    assert(assembly.count(ComponentFamily::Cpu) == 1);
    assert(assembly.count(ComponentFamily::Battery) == 2);
    assert(assembly.count(ComponentFamily::Thruster) == 0);
    assert(near(assembly.installedMassKg(), 10.5));
}

void rejectsInvalidComponentsWithoutChangingAssembly()
{
    SatelliteAssembly assembly;
    auto invalid = component("invalid", ComponentFamily::Thruster, 0.0);

    assert(!assembly.install(invalid));
    assert(assembly.empty());
    assert(near(assembly.installedMassKg(), 0.0));

    assert(assembly.install(component("cpu", ComponentFamily::Cpu, 2.0)));
    invalid.massKg = 3.0;
    invalid.condition = 1.5;
    assert(!assembly.install(invalid));
    assert(assembly.installedCount() == 1);
    assert(near(assembly.installedMassKg(), 2.0));
}

void uninstallsAndReturnsTheOriginalComponentState()
{
    SatelliteAssembly assembly;
    auto original = component("scoop-rare", ComponentFamily::CollectionScoop, 7.25);
    original.rarityId = "opaque-rarity-42";
    original.quality = 0.73;
    original.condition = 0.41;

    assert(assembly.install(original));
    const auto removed = assembly.uninstallAt(0);
    assert(removed.has_value());
    assert(removed->definitionId == original.definitionId);
    assert(removed->family == original.family);
    assert(removed->rarityId == original.rarityId);
    assert(near(removed->quality, original.quality));
    assert(near(removed->condition, original.condition));
    assert(near(removed->massKg, original.massKg));
    assert(assembly.empty());
    assert(near(assembly.installedMassKg(), 0.0));

    assert(!assembly.uninstallAt(0).has_value());
}

void clearResetsInstalledOwnership()
{
    SatelliteAssembly assembly;
    assert(assembly.install(component("cpu", ComponentFamily::Cpu, 1.0)));
    assert(assembly.install(component("solar", ComponentFamily::SolarPanel, 2.0)));
    assembly.clear();

    assert(assembly.empty());
    assert(assembly.installedCount() == 0);
    assert(near(assembly.installedMassKg(), 0.0));
    assert(assembly.count(ComponentFamily::Cpu) == 0);
}

} // namespace

int main()
{
    installsDistinctPhysicalInstancesAndTracksMass();
    rejectsInvalidComponentsWithoutChangingAssembly();
    uninstallsAndReturnsTheOriginalComponentState();
    clearResetsInstalledOwnership();
    std::cout << "All satellite assembly tests passed.\\n";
    return 0;
}
