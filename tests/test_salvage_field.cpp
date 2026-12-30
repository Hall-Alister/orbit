#include "core/PrototypeSalvage.h"
#include "core/SalvageField.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

namespace {

using namespace orbit::core;

void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

OrbitalState circularState()
{
    const double radiusKm = 7000.0;
    const double speed = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2
        / radiusKm);
    return {{radiusKm, 0.0}, {0.0, speed}};
}

ComponentState testComponent(
    const char *id,
    ComponentFamily family,
    double massKg
)
{
    return ComponentState{
        id, family, "test_rarity", 0.5, 0.5, massKg
    };
}

SalvageYield yield(
    std::initializer_list<MaterialYield> materials,
    std::optional<ComponentState> component = std::nullopt
)
{
    SalvageYield result;
    result.materials.assign(materials.begin(), materials.end());
    result.component = component;
    return result;
}

SalvageObjectDefinition smallDefinition(
    OrbitalState state = circularState()
)
{
    SalvageObjectDefinition definition;
    definition.name = "Small Test Debris";
    definition.sizeClass = DebrisSizeClass::Small;
    definition.state = state;
    definition.passYields = {
        yield({
            {CargoMaterial::ScrapMetal, 2.0},
            {CargoMaterial::Electronics, 0.5},
        })
    };
    return definition;
}

SalvageObjectDefinition largeDefinition(
    OrbitalState state = circularState()
)
{
    SalvageObjectDefinition definition;
    definition.name = "Large Test Debris";
    definition.sizeClass = DebrisSizeClass::Large;
    definition.state = state;
    definition.passYields = {
        yield({{CargoMaterial::ScrapMetal, 2.0}}),
        yield({{CargoMaterial::ScrapMetal, 2.0}}),
        yield(
            {{CargoMaterial::Electronics, 1.0}},
            testComponent("part", ComponentFamily::SolarPanel, 3.0))
    };
    return definition;
}

void testAddValidatesAndRejectsDuplicates()
{
    SalvageField field;
    require(field.empty(), "new salvage field is empty");
    require(!field.add(0, smallDefinition()),
            "zero identity is rejected");
    require(!field.add(1, SalvageObjectDefinition{}),
            "empty definition is rejected");

    auto twoPassSmall = smallDefinition();
    twoPassSmall.passYields.push_back(yield({{CargoMaterial::ScrapMetal, 1.0}}));
    require(!field.add(1, twoPassSmall),
            "small object must have one pass yield");

    auto onePassLarge = largeDefinition();
    onePassLarge.passYields.resize(1);
    require(!field.add(1, onePassLarge),
            "large object must have more than one pass yield");

    require(field.add(1, smallDefinition()),
            "valid small object is added");
    require(!field.add(1, smallDefinition()),
            "duplicate object identity is rejected");
    require(field.add(2, largeDefinition()),
            "valid large object is added");
    require(field.size() == 2,
            "rejected additions leave field size unchanged");
}

void testSmallDebrisIsCapturedPassively()
{
    SalvageField field;
    const OrbitalState satellite = circularState();
    require(field.add(10, smallDefinition()),
            "small debris is added");
    CargoHold cargo(20.0);
    std::vector<SalvageEvent> events;

    const auto contacts = field.contacts(satellite.positionKm);
    require(contacts.size() == 1 && contacts[0].distanceKm == 0.0,
            "contact snapshot reports zero distance at the same position");

    require(field.processCapturePasses(satellite, 400.0, cargo, events),
            "valid capture pass succeeds");
    require(events.size() == 1
                && events[0].type == SalvageEvent::Type::SmallRecovered
                && events[0].debrisId == 10
                && events[0].chunkMassKg == 2.5,
            "small debris produces one recovered event");
    require(std::abs(cargo.totalMassKg() - 2.5) < 1e-12,
            "small debris yield enters cargo");
    require(std::abs(cargo.materialMassKg(CargoMaterial::ScrapMetal) - 2.0)
                < 1e-12,
            "small debris scrap metal is tracked");
    require(std::abs(cargo.materialMassKg(CargoMaterial::Electronics) - 0.5)
                < 1e-12,
            "small debris electronics are tracked");
    require(field.empty(), "captured small debris is removed from the field");

    events.clear();
    require(field.processCapturePasses(satellite, 400.0, cargo, events),
            "second capture pass with empty field succeeds");
    require(events.empty(), "removed debris produces no further event");
}

void testLargeDebrisNeedsSeparatePassesAndKeepsProgress()
{
    SalvageField field;
    const OrbitalState inside = circularState();
    const OrbitalState outside{{9000.0, 0.0}, {0.0, 6.0}};
    require(field.add(20, largeDefinition()),
            "large debris is added");
    CargoHold cargo(20.0);
    std::vector<SalvageEvent> events;

    require(field.processCapturePasses(inside, 400.0, cargo, events),
            "first large pass succeeds");
    require(events.size() == 1
                && events[0].type == SalvageEvent::Type::LargeChunkRecovered
                && events[0].passesCompleted == 1
                && events[0].passesRequired == 3,
            "first large pass recovers one chunk");
    require(std::abs(cargo.totalMassKg() - 2.0) < 1e-12,
            "first large chunk adds expected cargo mass");
    require(field.size() == 1, "large debris stays after partial recovery");

    events.clear();
    require(field.processCapturePasses(inside, 400.0, cargo, events),
            "staying inside the envelope is handled safely");
    require(events.empty(), "staying inside does not count as another pass");
    require(std::abs(cargo.totalMassKg() - 2.0) < 1e-12,
            "staying inside does not add cargo");

    events.clear();
    require(field.processCapturePasses(outside, 400.0, cargo, events),
            "leaving the envelope resets the pass latch");
    require(events.empty(), "leaving the envelope produces no recovery");
    require(field.processCapturePasses(inside, 400.0, cargo, events)
                && events.size() == 1
                && events[0].type == SalvageEvent::Type::LargeChunkRecovered
                && events[0].passesCompleted == 2,
            "second entry recovers the second chunk");
    require(std::abs(cargo.totalMassKg() - 4.0) < 1e-12,
            "second large chunk adds expected cargo mass");

    events.clear();
    require(field.processCapturePasses(outside, 400.0, cargo, events),
            "second exit succeeds");
    require(field.processCapturePasses(inside, 400.0, cargo, events),
            "third entry completes recovery");
    require(events.size() == 1
                && events[0].type == SalvageEvent::Type::LargeCompleted
                && events[0].passesCompleted == 3
                && events[0].passesRequired == 3
                && events[0].includesComponent,
            "final large pass reports completion with component");
    require(std::abs(cargo.materialMassKg(CargoMaterial::ScrapMetal) - 4.0)
                < 1e-12,
            "large debris accumulated material chunks");
    require(std::abs(cargo.materialMassKg(CargoMaterial::Electronics) - 1.0)
                < 1e-12,
            "large final chunk added electronics");
    require(cargo.components().size() == 1
                && cargo.components().components()[0].definitionId == "part",
            "final large chunk added the component instance");
    require(std::abs(cargo.totalMassKg() - 8.0) < 1e-12,
            "completed large debris cargo mass is correct");
    require(field.empty(), "fully recovered large debris is removed");
}

void testCargoLimitRejectsChunkWithoutMutatingProgress()
{
    SalvageField field;
    const OrbitalState inside = circularState();
    const OrbitalState outside{{9000.0, 0.0}, {0.0, 6.0}};
    require(field.add(30, largeDefinition()),
            "large debris is added");
    CargoHold cargo(3.0);
    require(cargo.addMaterial(CargoMaterial::ScrapMetal, 1.5),
            "cargo is partly filled before recovery");
    std::vector<SalvageEvent> events;

    require(field.processCapturePasses(inside, 400.0, cargo, events),
            "cargo-full capture pass is handled");
    require(events.size() == 1
                && events[0].type == SalvageEvent::Type::CargoFull
                && events[0].passesCompleted == 0,
            "oversized chunk reports cargo full");
    require(std::abs(cargo.totalMassKg() - 1.5) < 1e-12,
            "rejected chunk does not enter cargo");
    const auto contacts = field.contacts(inside.positionKm);
    require(contacts.size() == 1 && contacts[0].passesCompleted == 0,
            "rejected chunk does not advance multi-pass progress");

    events.clear();
    require(field.processCapturePasses(inside, 400.0, cargo, events),
            "staying inside after cargo-full is handled");
    require(events.empty(),
            "cargo-full event does not repeat while still inside");

    require(field.processCapturePasses(outside, 400.0, cargo, events),
            "leaving after cargo-full succeeds");
    events.clear();
    require(field.processCapturePasses(inside, 400.0, cargo, events)
                && events.size() == 1
                && events[0].type == SalvageEvent::Type::CargoFull,
            "re-entering still reports cargo full when space is insufficient");
    require(std::abs(cargo.totalMassKg() - 1.5) < 1e-12,
            "cargo stays unchanged after rejected re-entry");
}

void testInvalidCaptureArgumentsLeaveStateUnchanged()
{
    SalvageField field;
    require(field.add(40, smallDefinition()),
            "small debris is added");
    CargoHold cargo(20.0);
    std::vector<SalvageEvent> events;

    OrbitalState invalidState{
        {std::numeric_limits<double>::infinity(), 0.0}, {0.0, 0.0}};
    require(!field.processCapturePasses(invalidState, 400.0, cargo, events),
            "non-finite satellite state is rejected");
    require(!field.processCapturePasses(
                circularState(), 0.0, cargo, events),
            "non-positive capture radius is rejected");
    require(!field.processCapturePasses(
                circularState(), 400.0, cargo, events)
                ? false : true,
            "valid arguments are accepted");
    require(field.empty(), "valid pass still works after invalid checks");
}

void testPrototypeFieldIsDeterministicAndStartsWithSmallAndLargeDebris()
{
    SalvageField first = buildPrototypeSalvageField();
    SalvageField second = buildPrototypeSalvageField();
    require(first.size() == 9 && second.size() == 9,
            "prototype field has nine deterministic engineering objects");

    const OrbitalState satellite = circularState();
    const auto firstContacts = first.contacts(satellite.positionKm);
    const auto secondContacts = second.contacts(satellite.positionKm);
    require(firstContacts.size() == secondContacts.size(),
            "prototype field contacts have stable size");
    bool hasSmall = false;
    bool hasLarge = false;
    for (std::size_t index = 0; index < firstContacts.size(); ++index) {
        require(firstContacts[index].id == secondContacts[index].id
                    && firstContacts[index].name == secondContacts[index].name
                    && firstContacts[index].positionKm.x
                        == secondContacts[index].positionKm.x
                    && firstContacts[index].positionKm.y
                        == secondContacts[index].positionKm.y,
                "prototype field is deterministic");
        if (firstContacts[index].sizeClass == DebrisSizeClass::Small) {
            hasSmall = true;
        }
        if (firstContacts[index].sizeClass == DebrisSizeClass::Large) {
            hasLarge = true;
            require(firstContacts[index].passesRequired == 3,
                    "prototype large object uses three passes");
        }
    }
    require(hasSmall && hasLarge,
            "prototype field contains both small and large debris");

    // Debris must not start inside the capture envelope or travel with the
    // satellite (D-085): the satellite meets the first object after a real
    // part of an orbit, not at deploy.
    CargoHold cargo(20.0);
    std::vector<SalvageEvent> events;
    require(first.processCapturePasses(satellite, 400.0, cargo, events),
            "prototype initial pass succeeds");
    require(events.empty() && cargo.totalMassKg() == 0.0,
            "debris is not captured at the deploy position");

    OrbitalState moving = circularState();
    OrbitalSimulation simulation;
    const double dt = 1.0 / 120.0;
    double elapsed = 0.0;
    bool capturedPanel = false;
    while (elapsed < 900.0 && !capturedPanel) {
        require(simulation.advance(moving, {0.0, 0.0}, dt),
                "prototype orbit integration succeeds");
        require(first.advanceFixedSteps(1, dt),
                "prototype debris advance succeeds");
        events.clear();
        require(first.processCapturePasses(moving, 400.0, cargo, events),
                "prototype capture pass succeeds");
        for (const SalvageEvent &event : events) {
            if (event.name == "Solar Panel Shard"
                && event.type == SalvageEvent::Type::SmallRecovered) {
                capturedPanel = true;
            }
        }
        elapsed += dt;
    }
    require(capturedPanel, "solar panel shard is captured on the first pass");
    require(elapsed < 900.0, "the first pass happens within the first orbit");
    require(first.size() < 9, "captured prototype debris is removed");
    require(cargo.totalMassKg() > 0.0,
            "prototype capture puts salvage in cargo");
}

void testDebrisAdvancesWithFixedSteps()
{
    SalvageField field;
    require(field.add(50, smallDefinition()),
            "debris is added for advance test");
    const auto before = field.contacts(circularState().positionKm);
    require(field.advanceFixedSteps(120, 1.0 / 120.0),
            "fixed-step advance succeeds");
    const auto after = field.contacts(circularState().positionKm);
    require(before.size() == 1 && after.size() == 1,
            "advance keeps debris present");
    require(before[0].positionKm.y != after[0].positionKm.y,
            "advance moves debris along its orbit");
    require(!field.advanceFixedSteps(1, 0.0),
            "non-positive fixed step is rejected");
}

} // namespace

int main()
{
    testAddValidatesAndRejectsDuplicates();
    testSmallDebrisIsCapturedPassively();
    testLargeDebrisNeedsSeparatePassesAndKeepsProgress();
    testCargoLimitRejectsChunkWithoutMutatingProgress();
    testInvalidCaptureArgumentsLeaveStateUnchanged();
    testPrototypeFieldIsDeterministicAndStartsWithSmallAndLargeDebris();
    testDebrisAdvancesWithFixedSteps();

    std::cout << "All Orbit Janitor salvage field tests passed.\n";
    return EXIT_SUCCESS;
}
