#include "core/CargoHold.h"
#include "core/OrbitalSimulation.h"
#include "core/PrototypeSalvage.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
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

// The prototype debris field must not travel with the satellite (D-085).
// On the unpowered 7000 km deployment orbit, the satellite meets each object
// once during the first orbit: small objects are recovered, large wrecks take
// one pass and then separate far from the satellite until the next approach.
void testDebrisDoesNotTravelWithSatellite()
{
    SalvageField field = buildPrototypeSalvageField();
    require(field.size() == 4, "the prototype field has four objects");

    const double mu =
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2;
    OrbitalState satellite{
        {7000.0, 0.0}, {0.0, std::sqrt(mu / 7000.0)}};
    OrbitalSimulation simulation;
    CargoHold cargo(20.0);
    const double dt = 1.0 / 120.0;

    std::map<std::string, int> smallRecovered;
    std::map<std::string, int> largeChunks;
    double firstSalvageTime = -1.0;

    double t = 0.0;
    while (t < 1800.0) {
        require(simulation.advance(satellite, {0.0, 0.0}, dt),
                "satellite integration succeeds");
        require(field.advanceFixedSteps(1, dt), "debris integration succeeds");
        std::vector<SalvageEvent> events;
        require(field.processCapturePasses(satellite, 400.0, cargo, events),
                "capture pass processing succeeds");
        for (const SalvageEvent &event : events) {
            if (event.type == SalvageEvent::Type::SmallRecovered) {
                smallRecovered[event.name] += 1;
                if (firstSalvageTime < 0.0) {
                    firstSalvageTime = t;
                }
            } else if (event.type == SalvageEvent::Type::LargeChunkRecovered) {
                largeChunks[event.name] += 1;
            }
        }
        t += dt;
    }

    require(smallRecovered["Solar Panel Shard"] == 1,
            "the panel shard is recovered once in the first orbit");
    require(smallRecovered["Avionics Module"] == 1,
            "the avionics module is recovered once in the first orbit");
    require(firstSalvageTime > 0.0 && firstSalvageTime < 600.0,
            "the first salvage happens within the first minutes of the orbit");
    require(largeChunks["Solar Truss Wreck"] == 1,
            "the solar truss gives one pass in the first orbit");
    require(largeChunks["Battery Cask Wreck"] == 1,
            "the battery cask gives one pass in the first orbit");

    // The remaining large wrecks must have separated from the satellite; if
    // debris travelled with the satellite, the distance would stay small.
    const auto contacts = field.contacts(satellite.positionKm);
    require(contacts.size() == 2, "the two large wrecks remain");
    for (const auto &contact : contacts) {
        require(contact.distanceKm > 500.0,
                "debris leaves the capture envelope and separates from the satellite");
        require(contact.passesCompleted == 1,
                "large wrecks keep one pass after the satellite moves on");
        require(!contact.inCaptureEnvelope,
                "large wrecks are outside the capture envelope after the pass");
    }
}

} // namespace

int main()
{
    testDebrisDoesNotTravelWithSatellite();

    std::cout << "All Orbit Janitor prototype salvage tests passed.\n";
    return EXIT_SUCCESS;
}
