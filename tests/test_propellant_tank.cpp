#include "core/PropellantTank.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {

using orbit::core::PropellantTank;

void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testValidTankTracksCapacityAndMass()
{
    const PropellantTank tank(100.0, 40.0);
    require(tank.isValid(), "finite in-range tank state is valid");
    require(tank.capacityKg() == 100.0, "capacity is retained");
    require(tank.propellantMassKg() == 40.0, "stored mass is retained");
    require(tank.remainingCapacityKg() == 60.0,
            "remaining capacity is derived");
}

void testConsumptionIsBoundedAndAtomic()
{
    PropellantTank tank(100.0, 40.0);
    require(tank.consume(12.5), "available propellant can be consumed");
    require(tank.propellantMassKg() == 27.5,
            "consumption reduces stored propellant mass");

    require(!tank.consume(30.0), "consumption beyond available mass is rejected");
    require(!tank.consume(0.0), "zero consumption is rejected");
    require(!tank.consume(-1.0), "negative consumption is rejected");
    require(!tank.consume(std::numeric_limits<double>::infinity()),
            "non-finite consumption is rejected");
    require(tank.propellantMassKg() == 27.5,
            "rejected consumption leaves stored mass unchanged");
}

void testRefillIsBoundedAndAtomic()
{
    PropellantTank tank(100.0, 40.0);
    require(tank.refill(25.0), "propellant can be added within capacity");
    require(tank.propellantMassKg() == 65.0,
            "refill increases stored propellant mass");
    require(tank.remainingCapacityKg() == 35.0,
            "remaining capacity updates after refill");

    require(!tank.refill(36.0), "refill beyond capacity is rejected");
    require(!tank.refill(0.0), "zero refill is rejected");
    require(!tank.refill(-1.0), "negative refill is rejected");
    require(!tank.refill(std::numeric_limits<double>::quiet_NaN()),
            "non-finite refill is rejected");
    require(tank.propellantMassKg() == 65.0,
            "rejected refill leaves stored mass unchanged");
}

void testInvalidInitialStatesCannotBeMutated()
{
    const double infinity = std::numeric_limits<double>::infinity();
    const PropellantTank zeroCapacity(0.0, 0.0);
    const PropellantTank negativeCapacity(-1.0, 0.0);
    const PropellantTank negativeMass(100.0, -1.0);
    const PropellantTank overfilled(100.0, 101.0);
    const PropellantTank nonFinite(infinity, 0.0);

    require(!zeroCapacity.isValid(), "zero capacity is invalid");
    require(!negativeCapacity.isValid(), "negative capacity is invalid");
    require(!negativeMass.isValid(), "negative stored mass is invalid");
    require(!overfilled.isValid(), "stored mass above capacity is invalid");
    require(!nonFinite.isValid(), "non-finite tank state is invalid");
    require(!overfilled.consume(1.0) && !overfilled.refill(1.0),
            "invalid tank state cannot be mutated");
}

void testEmptyAndFullBoundaryStates()
{
    PropellantTank empty(50.0, 0.0);
    require(empty.isValid(), "empty tank is a valid state");
    require(!empty.consume(1.0), "empty tank cannot consume propellant");
    require(empty.refill(50.0), "empty tank can be filled to capacity");
    require(empty.propellantMassKg() == 50.0,
            "full tank reports exact capacity");

    require(!empty.refill(0.1), "full tank cannot be overfilled");
}

} // namespace

int main()
{
    testValidTankTracksCapacityAndMass();
    testConsumptionIsBoundedAndAtomic();
    testRefillIsBoundedAndAtomic();
    testInvalidInitialStatesCannotBeMutated();
    testEmptyAndFullBoundaryStates();

    std::cout << "All Orbit Janitor propellant tank tests passed.\n";
    return EXIT_SUCCESS;
}
