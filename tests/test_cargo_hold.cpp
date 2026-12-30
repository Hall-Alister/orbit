#include "core/CargoHold.h"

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

ComponentState component(
    const char *definitionId,
    ComponentFamily family,
    double massKg
)
{
    return ComponentState{
        definitionId, family, "test_rarity", 0.6, 0.7, massKg
    };
}

void testRejectsInvalidCapacity()
{
    require(!CargoHold(0.0).isValid(), "zero capacity is invalid");
    require(!CargoHold(-5.0).isValid(), "negative capacity is invalid");
    require(!CargoHold(std::numeric_limits<double>::quiet_NaN()).isValid(),
            "non-finite capacity is invalid");

    CargoHold invalid(0.0);
    require(!invalid.addMaterial(CargoMaterial::ScrapMetal, 1.0),
            "invalid cargo hold rejects materials");
    require(!invalid.addComponent(component("cpu", ComponentFamily::Cpu, 2.0)),
            "invalid cargo hold rejects components");
    require(invalid.totalMassKg() == 0.0,
            "invalid cargo hold stays empty");
}

void testTracksMaterialsAndComponentsWithCapacityLimit()
{
    CargoHold cargo(10.0);
    require(cargo.isValid(), "positive capacity is valid");
    require(cargo.canFit(4.0), "empty hold fits a valid yield");

    require(cargo.addMaterial(CargoMaterial::ScrapMetal, 2.5),
            "material within capacity is accepted");
    require(cargo.addMaterial(CargoMaterial::Electronics, 1.0),
            "second material within capacity is accepted");
    require(cargo.addComponent(component("cpu", ComponentFamily::Cpu, 2.0)),
            "component within capacity is accepted");

    require(std::abs(cargo.totalMassKg() - 5.5) < 1e-12,
            "cargo mass sums materials and components");
    require(std::abs(cargo.materialMassKg() - 3.5) < 1e-12,
            "material mass excludes component mass");
    require(std::abs(cargo.materialMassKg(CargoMaterial::ScrapMetal) - 2.5)
                < 1e-12,
            "scrap metal mass is tracked separately");
    require(std::abs(cargo.materialMassKg(CargoMaterial::Electronics) - 1.0)
                < 1e-12,
            "electronics mass is tracked separately");
    require(std::abs(cargo.componentMassKg() - 2.0) < 1e-12,
            "component mass is tracked separately");
    require(cargo.components().size() == 1,
            "component instance is retained");
    require(std::abs(cargo.remainingCapacityKg() - 4.5) < 1e-12,
            "remaining capacity reflects current cargo mass");

    const auto materials = cargo.materials();
    require(materials.size() == 2, "both non-empty material entries are listed");
    require(materials[0].material == CargoMaterial::ScrapMetal
                && materials[0].massKg == 2.5,
            "scrap metal entry is present in deterministic order");
    require(materials[1].material == CargoMaterial::Electronics
                && materials[1].massKg == 1.0,
            "electronics entry is present in deterministic order");

    require(!cargo.addMaterial(CargoMaterial::ScrapMetal, 4.6),
            "material that would exceed capacity is rejected");
    require(!cargo.addComponent(
                component("battery", ComponentFamily::Battery, 4.6)),
            "component that would exceed capacity is rejected");
    require(std::abs(cargo.totalMassKg() - 5.5) < 1e-12,
            "rejected additions leave cargo mass unchanged");
    require(cargo.components().size() == 1,
            "rejected component addition leaves inventory unchanged");

    require(cargo.addMaterial(CargoMaterial::Electronics, 4.5),
            "exact remaining capacity can be filled");
    require(!cargo.addMaterial(CargoMaterial::ScrapMetal, 0.01),
            "full cargo rejects any further material");
    require(!cargo.canFit(0.0), "non-positive yield cannot fit");
    require(!cargo.canFit(-1.0), "negative yield cannot fit");
    require(!cargo.canFit(std::numeric_limits<double>::infinity()),
            "non-finite yield cannot fit");

    cargo.clear();
    require(cargo.totalMassKg() == 0.0 && cargo.components().empty(),
            "clear removes all cargo");
    require(cargo.canFit(10.0), "cleared cargo restores full capacity");
}

void testRejectsInvalidItems()
{
    CargoHold cargo(20.0);
    require(!cargo.addMaterial(static_cast<CargoMaterial>(99), 1.0),
            "unknown material type is rejected");
    require(!cargo.addMaterial(CargoMaterial::ScrapMetal, 0.0),
            "zero material mass is rejected");
    require(!cargo.addMaterial(CargoMaterial::ScrapMetal, -1.0),
            "negative material mass is rejected");
    require(!cargo.addMaterial(
                CargoMaterial::ScrapMetal,
                std::numeric_limits<double>::quiet_NaN()),
            "non-finite material mass is rejected");

    ComponentState invalid = component("cpu", ComponentFamily::Cpu, 2.0);
    invalid.condition = 2.0;
    require(!cargo.addComponent(invalid),
            "invalid component instance is rejected");
    require(cargo.totalMassKg() == 0.0,
            "invalid cargo additions leave the hold unchanged");
    require(cargo.materials().empty(),
            "empty material list has no zero-mass entries");
}

} // namespace

int main()
{
    testRejectsInvalidCapacity();
    testTracksMaterialsAndComponentsWithCapacityLimit();
    testRejectsInvalidItems();

    std::cout << "All Orbit Janitor cargo hold tests passed.\n";
    return EXIT_SUCCESS;
}
