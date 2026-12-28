#include "core/ComponentInventory.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {

void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

orbit::core::ComponentState component(
    const char *definition,
    double massKg)
{
    return {
        definition,
        orbit::core::ComponentFamily::Thruster,
        "common",
        1.0,
        1.0,
        massKg
    };
}

void testEmptyInventory()
{
    orbit::core::ComponentInventory inventory;
    require(inventory.empty(), "new inventory is empty");
    require(inventory.size() == 0, "new inventory has zero entries");
    require(inventory.totalMassKg() == 0.0, "new inventory has zero mass");
}

void testAddComponentsAndTrackMass()
{
    orbit::core::ComponentInventory inventory;
    require(inventory.add(component("thruster-a", 12.5)), "valid component is added");
    require(inventory.add(component("battery-b", 7.25)), "second component is added");
    require(inventory.size() == 2, "inventory contains both components");
    require(std::abs(inventory.totalMassKg() - 19.75) < 1e-12,
            "inventory mass is the sum of component masses");
    require(inventory.components()[0].definitionId == "thruster-a",
            "component order is preserved");
}

void testIdenticalDefinitionsCanBeSeparateInstances()
{
    orbit::core::ComponentInventory inventory;
    require(inventory.add(component("thruster-a", 12.5)), "first instance is added");
    require(inventory.add(component("thruster-a", 12.5)), "second identical instance is added");
    require(inventory.size() == 2, "identical definitions are not collapsed into a stack");
    require(std::abs(inventory.totalMassKg() - 25.0) < 1e-12,
            "both physical instances contribute mass");
}

void testInvalidComponentIsRejectedWithoutMutation()
{
    orbit::core::ComponentInventory inventory;
    auto invalid = component("bad", 0.0);
    require(!inventory.add(invalid), "invalid component is rejected");
    require(inventory.empty(), "rejected component does not change inventory");
    require(inventory.totalMassKg() == 0.0, "rejected component does not change mass");
}

void testRemoveReturnsComponentAndUpdatesMass()
{
    orbit::core::ComponentInventory inventory;
    inventory.add(component("first", 5.0));
    inventory.add(component("second", 8.0));

    const auto removed = inventory.removeAt(0);
    require(removed.has_value(), "valid index returns removed component");
    require(removed->definitionId == "first", "removed component is returned");
    require(inventory.size() == 1, "removed component leaves inventory");
    require(inventory.components()[0].definitionId == "second",
            "remaining component order is preserved");
    require(std::abs(inventory.totalMassKg() - 8.0) < 1e-12,
            "removal subtracts component mass");

    require(!inventory.removeAt(1), "out-of-range index is rejected");
    require(inventory.size() == 1, "invalid removal does not mutate inventory");
}

void testMassOverflowIsRejected()
{
    orbit::core::ComponentInventory inventory;
    const double largeMass = std::numeric_limits<double>::max();
    require(inventory.add(component("large-a", largeMass)),
            "first finite large component is accepted");
    require(!inventory.add(component("large-b", largeMass)),
            "component that would overflow aggregate mass is rejected");
    require(inventory.size() == 1, "overflow rejection leaves inventory unchanged");
    require(inventory.totalMassKg() == largeMass,
            "overflow rejection preserves the previous mass total");
}

void testClearResetsContentsAndMass()
{
    orbit::core::ComponentInventory inventory;
    inventory.add(component("first", 5.0));
    inventory.clear();
    require(inventory.empty(), "clear removes all components");
    require(inventory.totalMassKg() == 0.0, "clear resets aggregate mass");
}

} // namespace

int main()
{
    testEmptyInventory();
    testAddComponentsAndTrackMass();
    testIdenticalDefinitionsCanBeSeparateInstances();
    testInvalidComponentIsRejectedWithoutMutation();
    testRemoveReturnsComponentAndUpdatesMass();
    testMassOverflowIsRejected();
    testClearResetsContentsAndMass();

    std::cout << "All Orbit Janitor component inventory tests passed.\n";
    return EXIT_SUCCESS;
}
