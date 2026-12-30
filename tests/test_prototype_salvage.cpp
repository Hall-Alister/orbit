#include "core/CargoHold.h"
#include "core/OrbitalSimulation.h"
#include "core/PrototypeSalvage.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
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
    require(field.size() == 9, "the provisional test field has nine objects");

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
    require(contacts.size() >= 2,
            "large wrecks and later deterministic crossings remain");
    bool solarTrussRemains = false;
    bool batteryCaskRemains = false;
    for (const auto &contact : contacts) {
        if (contact.sizeClass != DebrisSizeClass::Large) {
            continue;
        }
        if (contact.name == "Solar Truss Wreck") {
            solarTrussRemains = true;
        } else if (contact.name == "Battery Cask Wreck") {
            batteryCaskRemains = true;
        }
        require(contact.distanceKm > 500.0,
                "large debris separates after a capture pass");
        require(contact.passesCompleted == 1,
                "large wrecks keep one pass after the satellite moves on");
        require(!contact.inCaptureEnvelope,
                "large wrecks are outside the capture envelope after the pass");
    }
    require(solarTrussRemains && batteryCaskRemains,
            "the two original large wrecks remain after their first pass");
}

void testEverySlotFamilyAndPreparationMaterialsAreRecoverable()
{
    using Family = ComponentFamily;
    SalvageField field = buildPrototypeSalvageField();
    CargoHold cargo(20.0);
    std::set<Family> recoveredFamilies;
    double recoveredTotalKg = 0.0;
    double maxCargoLoadKg = 0.0;
    double recoveredScrapKg = 0.0;
    double recoveredOrdinaryMetalKg = 0.0;
    double recoveredElectronicsKg = 0.0;
    const auto objects = field.contacts({0.0, 0.0});

    for (const SalvageContactSnapshot &object : objects) {
        // Repeated deterministic entries stand in for separate orbits. Each
        // pass still goes through SalvageField's capture and release latch.
        for (int pass = 0; pass < object.passesRequired; ++pass) {
            const OrbitalState outside{{1'000'000.0, 0.0}, {0.0, 0.0}};
            std::vector<SalvageEvent> events;
            require(field.processCapturePasses(outside, 400.0, cargo, events),
                    "release hysteresis succeeds between test passes");
            const OrbitalState atObject{object.positionKm, object.velocityKmPerSecond};
            events.clear();
            require(field.processCapturePasses(atObject, 400.0, cargo, events),
                    "prototype object capture succeeds");
            for (const SalvageEvent &event : events) {
                if (event.type == SalvageEvent::Type::CargoFull) {
                    maxCargoLoadKg = std::max(maxCargoLoadKg, cargo.totalMassKg());
                    cargo.clear(); // model unloading between separate flights
                    --pass; // retry the blocked pass after the release below
                    break;
                }
                recoveredTotalKg += event.chunkMassKg;
            }
            for (const ComponentState &component : cargo.components().components()) {
                recoveredFamilies.insert(component.family);
            }
            recoveredScrapKg += cargo.materialMassKg(CargoMaterial::ScrapMetal);
            recoveredOrdinaryMetalKg += cargo.materialMassKg(CargoMaterial::OrdinaryMetal);
            recoveredElectronicsKg += cargo.materialMassKg(CargoMaterial::Electronics);
            maxCargoLoadKg = std::max(maxCargoLoadKg, cargo.totalMassKg());
            // Each field object is its own convenient 20 kg flight load.
            cargo.clear();
        }
    }

    const std::set<Family> expected{
        Family::Thruster, Family::FuelTank, Family::Cpu, Family::SolarPanel,
        Family::Battery, Family::CollectionScoop, Family::Cables,
        Family::Insulation};
    require(recoveredFamilies == expected,
            "all eight first-version slot families are recoverable");
    require(recoveredTotalKg > 20.0,
            "the whole deterministic field yields more than one cargo load");
    require(maxCargoLoadKg <= 20.0,
            "every recovered pass fits the provisional cargo limit");
    require(recoveredScrapKg >= 5.0,
            "field materials can cover the provisional preparation kit scrap");
    require(recoveredOrdinaryMetalKg >= 4.0,
            "field materials can cover the spare PDU metal recipe");
    require(recoveredElectronicsKg >= 2.0,
            "field materials can cover preparation and spare PDU electronics");
}

} // namespace

int main()
{
    testDebrisDoesNotTravelWithSatellite();
    testEverySlotFamilyAndPreparationMaterialsAreRecoverable();

    std::cout << "All Orbit Janitor prototype salvage tests passed.\n";
    return EXIT_SUCCESS;
}
