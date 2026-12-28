#include "core/OrbitalDebris.h"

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

OrbitalDebris debris(std::uint64_t id, double xKm, double yKm,
                     double vxKmPerSecond, double vyKmPerSecond)
{
    return {id, {{xKm, yKm}, {vxKmPerSecond, vyKmPerSecond}}};
}

void testAddRejectsInvalidAndDuplicateObjects()
{
    OrbitalDebrisField field;
    require(field.empty(), "new debris field is empty");
    require(field.add(debris(1, 7000.0, 0.0, 0.0, 7.5)),
            "valid debris is added");
    require(!field.add(debris(1, 7100.0, 0.0, 0.0, 7.4)),
            "duplicate debris identity is rejected");
    require(!field.add(debris(2, 0.0, 0.0, 0.0, 0.0)),
            "debris at the gravity singularity is rejected");
    require(!field.add(debris(3, 7000.0, 0.0,
                              std::numeric_limits<double>::infinity(), 0.0)),
            "non-finite debris state is rejected");
    require(field.size() == 1, "rejected additions do not change the field");
}

void testDebrisAdvancesUnderEarthGravity()
{
    OrbitalDebrisField field;
    require(field.add(debris(7, 7000.0, 0.0, 0.0, 7.5)),
            "test debris is added");
    const auto initial = field.items().front().state;

    require(field.advance(1.0 / 120.0),
            "debris advances by a valid time step");
    const auto &advanced = field.items().front().state;
    require(advanced.positionKm.y > initial.positionKm.y,
            "debris advances along its initial velocity");
    require(advanced.velocityKmPerSecond.x < 0.0,
            "Earth gravity changes debris velocity toward Earth");
}

void testProximityQueryReturnsMatchingIdsInInsertionOrder()
{
    OrbitalDebrisField field;
    require(field.add(debris(10, 7001.0, 0.0, 0.0, 7.5)),
            "first debris is added");
    require(field.add(debris(20, 7010.0, 0.0, 0.0, 7.5)),
            "second debris is added");
    require(field.add(debris(30, 7025.0, 0.0, 0.0, 7.5)),
            "third debris is added");

    std::vector<std::uint64_t> matches{999};
    require(field.findWithinDistance({7000.0, 0.0}, 12.0, matches),
            "valid proximity query succeeds");
    require(matches.size() == 2 && matches[0] == 10 && matches[1] == 20,
            "proximity query returns only objects within the supplied radius");
}

void testInvalidQueryPreservesPreviousOutput()
{
    OrbitalDebrisField field;
    require(field.add(debris(4, 7000.0, 0.0, 0.0, 7.5)),
            "test debris is added");
    std::vector<std::uint64_t> matches{123};

    require(!field.findWithinDistance(
                {std::numeric_limits<double>::infinity(), 0.0}, 10.0, matches),
            "non-finite query position is rejected");
    require(matches.size() == 1 && matches.front() == 123,
            "invalid query leaves output unchanged");
    require(!field.findWithinDistance({7000.0, 0.0}, -1.0, matches),
            "negative query radius is rejected");
}

void testFailedAdvanceIsTransactional()
{
    OrbitalDebrisField field;
    require(field.add(debris(1, 7000.0, 0.0, 0.0, 7.5)),
            "valid debris is added");
    require(field.add(debris(2, 1e-300, 0.0, 0.0, 0.0)),
            "near-singularity debris state is initially valid");
    const auto firstBefore = field.items()[0].state;
    const auto secondBefore = field.items()[1].state;

    require(!field.advance(1.0),
            "step that makes an object invalid is rejected");
    require(field.items()[0].state.positionKm.x == firstBefore.positionKm.x
                && field.items()[0].state.positionKm.y == firstBefore.positionKm.y
                && field.items()[1].state.positionKm.x == secondBefore.positionKm.x
                && field.items()[1].state.positionKm.y == secondBefore.positionKm.y,
            "failed field update leaves every debris object unchanged");
}

void testRemoveUsesStableIdentity()
{
    OrbitalDebrisField field;
    require(field.add(debris(42, 7000.0, 0.0, 0.0, 7.5)),
            "debris is added");
    require(field.remove(42), "existing debris can be removed by identity");
    require(!field.remove(42), "missing debris cannot be removed twice");
    require(field.empty(), "removed debris no longer belongs to the field");
}

} // namespace

int main()
{
    testAddRejectsInvalidAndDuplicateObjects();
    testDebrisAdvancesUnderEarthGravity();
    testProximityQueryReturnsMatchingIdsInInsertionOrder();
    testInvalidQueryPreservesPreviousOutput();
    testFailedAdvanceIsTransactional();
    testRemoveUsesStableIdentity();

    std::cout << "All Orbit Janitor orbital debris tests passed.\n";
    return EXIT_SUCCESS;
}
