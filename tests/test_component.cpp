#include "core/Component.h"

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

orbit::core::ComponentState validComponent()
{
    return {
        "thruster-basic",
        orbit::core::ComponentFamily::Thruster,
        "common",
        1.0,
        0.75,
        12.5
    };
}

void testValidComponentState()
{
    const auto component = validComponent();
    require(component.isValid(), "a finite component with valid identifiers is accepted");
}

void testRarityQualityAndConditionRemainSeparate()
{
    auto component = validComponent();
    component.rarityId = "rare";
    component.quality = 2.5;
    component.condition = 0.1;
    require(component.isValid(), "rare quality and poor condition can coexist");

    component.condition = 0.0;
    require(component.isValid(), "zero condition represents a fully degraded component");

    component.condition = 1.0;
    require(component.isValid(), "full condition is valid");
}

void testEveryConfirmedComponentFamilyIsAccepted()
{
    using orbit::core::ComponentFamily;
    for (const auto family : {
             ComponentFamily::Cpu,
             ComponentFamily::Battery,
             ComponentFamily::SolarPanel,
             ComponentFamily::Insulation,
             ComponentFamily::Thruster,
             ComponentFamily::FuelTank,
             ComponentFamily::CollectionScoop}) {
        auto component = validComponent();
        component.family = family;
        require(component.isValid(), "each confirmed component family is valid");
    }
}

void testInvalidIdentifiersAndMeasurementsAreRejected()
{
    auto component = validComponent();
    component.definitionId.clear();
    require(!component.isValid(), "empty definition identifier is rejected");

    component = validComponent();
    component.rarityId.clear();
    require(!component.isValid(), "empty rarity identifier is rejected");

    component = validComponent();
    component.quality = 0.0;
    require(component.isValid(), "zero quality is valid and remains distinct from condition");

    component.quality = -0.01;
    require(!component.isValid(), "negative quality is rejected");

    component = validComponent();
    component.condition = -0.01;
    require(!component.isValid(), "negative condition is rejected");

    component.condition = 1.01;
    require(!component.isValid(), "condition above one is rejected");

    component = validComponent();
    component.massKg = 0.0;
    require(!component.isValid(), "non-positive mass is rejected");

    component.massKg = std::numeric_limits<double>::infinity();
    require(!component.isValid(), "non-finite mass is rejected");

    component = validComponent();
    component.quality = std::numeric_limits<double>::quiet_NaN();
    require(!component.isValid(), "non-finite quality is rejected");
}

void testUnknownComponentFamilyIsRejected()
{
    auto component = validComponent();
    component.family = static_cast<orbit::core::ComponentFamily>(255);
    require(!component.isValid(), "unknown component family values are rejected");
}

} // namespace

int main()
{
    testValidComponentState();
    testRarityQualityAndConditionRemainSeparate();
    testEveryConfirmedComponentFamilyIsAccepted();
    testInvalidIdentifiersAndMeasurementsAreRejected();
    testUnknownComponentFamilyIsRejected();

    std::cout << "All Orbit Janitor component-state tests passed.\n";
    return EXIT_SUCCESS;
}
