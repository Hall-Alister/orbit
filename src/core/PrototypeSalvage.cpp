#include "PrototypeSalvage.h"

#include "OrbitalSimulation.h"

#include <cmath>
#include <utility>

namespace orbit::core {

namespace {

constexpr std::uint64_t SmallPanelShardId = 1001;
constexpr std::uint64_t SmallAvionicsId = 1002;
constexpr std::uint64_t LargeTrussId = 1003;
constexpr std::uint64_t LargeBatteryCaskId = 1004;
constexpr std::uint64_t ThrusterDebrisId = 1005;
constexpr std::uint64_t FuelTankDebrisId = 1006;
constexpr std::uint64_t ScoopDebrisId = 1007;
constexpr std::uint64_t CablesDebrisId = 1008;
constexpr std::uint64_t InsulationDebrisId = 1009;

// Prototype deployment orbit radius. Debris orbits cross this radius at a
// clear angle and have different periods from the satellite, so debris does
// not travel with the satellite (D-085): the satellite passes each object
// once and must orbit around to meet it again. Orbits, phases, and values
// are engineering placeholders for the playable slice.
constexpr double PrototypeOrbitRadiusKm = 7000.0;
constexpr double DegreesToRadians = 3.14159265358979323846 / 180.0;

// Returns a point on an elliptical orbit (semi-major axis, eccentricity) that
// crosses the prototype deployment radius at the given polar angle. The true
// anomaly sign selects the inbound or outbound crossing. Counter-clockwise
// motion is used throughout.
OrbitalState crossingOrbit(
    double semiMajorAxisKm,
    double eccentricity,
    double angleDegrees,
    double trueAnomalySign
) noexcept
{
    const double radiusKm = PrototypeOrbitRadiusKm;
    const double semiLatusRectum =
        semiMajorAxisKm * (1.0 - eccentricity * eccentricity);
    double cosNu = (semiLatusRectum / radiusKm - 1.0) / eccentricity;
    cosNu = std::fmax(-1.0, std::fmin(1.0, cosNu));
    const double nu = std::acos(cosNu) * trueAnomalySign;
    const double speed = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2
        * (2.0 / radiusKm - 1.0 / semiMajorAxisKm));
    const double gamma = std::atan2(
        eccentricity * std::sin(nu), 1.0 + eccentricity * std::cos(nu));
    const double angle = angleDegrees * DegreesToRadians;
    const double ct = std::cos(angle);
    const double st = std::sin(angle);
    const double radialSpeed = speed * std::sin(gamma);
    const double tangentSpeed = speed * std::cos(gamma);
    return {
        {radiusKm * ct, radiusKm * st},
        {
            radialSpeed * ct - tangentSpeed * st,
            radialSpeed * st + tangentSpeed * ct,
        }
    };
}

SalvageYield materialYield(
    std::initializer_list<MaterialYield> materials
)
{
    SalvageYield yield;
    yield.materials.assign(materials.begin(), materials.end());
    return yield;
}

SalvageYield materialYieldWithComponent(
    std::initializer_list<MaterialYield> materials,
    ComponentState component
)
{
    SalvageYield yield = materialYield(materials);
    yield.component = std::move(component);
    return yield;
}

ComponentState prototypeComponent(
    std::string definitionId,
    ComponentFamily family,
    double quality,
    double condition,
    double massKg
)
{
    return ComponentState{
        std::move(definitionId),
        family,
        "prototype_common",
        quality,
        condition,
        massKg
    };
}

} // namespace

bool PrototypeSalvageSettings::isValid() const noexcept
{
    return std::isfinite(captureRadiusKm) && captureRadiusKm > 0.0
        && std::isfinite(cargoCapacityKg) && cargoCapacityKg > 0.0;
}

SalvageField buildPrototypeSalvageField()
{
    SalvageField field;

    // Captured immediately after deploy: a small, simple onboarding salvage.
    SalvageObjectDefinition panelShard;
    panelShard.name = "Solar Panel Shard";
    panelShard.sizeClass = DebrisSizeClass::Small;
    panelShard.state = crossingOrbit(7400.0, 0.06, 356.0, -1.0);
    panelShard.passYields = {
        materialYield({
            {CargoMaterial::ScrapMetal, 2.5},
            {CargoMaterial::Electronics, 1.0},
        })
    };
    (void)field.add(SmallPanelShardId, std::move(panelShard));

    // A second small object with a component, on a wider, slower orbit that
    // crosses the deployment orbit on the first pass after deploy.
    SalvageObjectDefinition avionics;
    avionics.name = "Avionics Module";
    avionics.sizeClass = DebrisSizeClass::Small;
    avionics.state = crossingOrbit(8000.0, 0.16, 354.0, -1.0);
    avionics.passYields = {
        materialYieldWithComponent(
            {{CargoMaterial::Electronics, 1.0}},
            prototypeComponent(
                "Salvaged CPU Module", ComponentFamily::Cpu,
                0.55, 0.65, 2.0))
    };
    (void)field.add(SmallAvionicsId, std::move(avionics));

    // Large objects require three separate capture passes. Each pass yields a
    // chunk; the final chunk also holds a component instance.
    SalvageObjectDefinition truss;
    truss.name = "Solar Truss Wreck";
    truss.sizeClass = DebrisSizeClass::Large;
    truss.state = crossingOrbit(7800.0, 0.12, 354.0, -1.0);
    truss.passYields = {
        materialYield({{CargoMaterial::ScrapMetal, 2.0}}),
        materialYield({{CargoMaterial::ScrapMetal, 2.0}}),
        materialYieldWithComponent(
            {{CargoMaterial::ScrapMetal, 2.0}},
            prototypeComponent(
                "Salvaged Solar Panel", ComponentFamily::SolarPanel,
                0.50, 0.60, 3.0))
    };
    (void)field.add(LargeTrussId, std::move(truss));

    SalvageObjectDefinition batteryCask;
    batteryCask.name = "Battery Cask Wreck";
    batteryCask.sizeClass = DebrisSizeClass::Large;
    batteryCask.state = crossingOrbit(8200.0, 0.18, 350.0, -1.0);
    batteryCask.passYields = {
        materialYield({
            {CargoMaterial::ScrapMetal, 1.5},
            {CargoMaterial::Electronics, 0.5},
        }),
        materialYield({
            {CargoMaterial::ScrapMetal, 1.5},
            {CargoMaterial::Electronics, 0.5},
        }),
        materialYieldWithComponent(
            {
                {CargoMaterial::ScrapMetal, 1.5},
                {CargoMaterial::Electronics, 0.5},
            },
            prototypeComponent(
                "Salvaged Battery Cell", ComponentFamily::Battery,
                0.45, 0.50, 3.0))
    };
    (void)field.add(LargeBatteryCaskId, std::move(batteryCask));

    // Provisional engineering test scenario additions (D-125): these small,
    // deterministic crossings make every first-version slot family
    // recoverable. Values are test content, not final salvage rules/balance.
    SalvageObjectDefinition thruster;
    thruster.name = "Thruster Assembly";
    thruster.sizeClass = DebrisSizeClass::Small;
    thruster.state = crossingOrbit(7600.0, 0.08, 342.0, -1.0);
    thruster.passYields = {
        materialYieldWithComponent(
            {{CargoMaterial::ScrapMetal, 1.0}},
            prototypeComponent(
                "Salvaged Thruster", ComponentFamily::Thruster,
                0.45, 0.55, 14.0))
    };
    (void)field.add(ThrusterDebrisId, std::move(thruster));

    SalvageObjectDefinition fuelTank;
    fuelTank.name = "Fuel Tank Section";
    fuelTank.sizeClass = DebrisSizeClass::Small;
    fuelTank.state = crossingOrbit(7700.0, 0.09, 334.0, -1.0);
    fuelTank.passYields = {
        materialYieldWithComponent(
            {
                {CargoMaterial::OrdinaryMetal, 4.0},
                {CargoMaterial::Electronics, 1.0},
            },
            prototypeComponent(
                "Salvaged Fuel Tank", ComponentFamily::FuelTank,
                0.45, 0.55, 8.0))
    };
    (void)field.add(FuelTankDebrisId, std::move(fuelTank));

    SalvageObjectDefinition scoop;
    scoop.name = "Collection Scoop";
    scoop.sizeClass = DebrisSizeClass::Small;
    scoop.state = crossingOrbit(7500.0, 0.07, 326.0, -1.0);
    scoop.passYields = {
        materialYieldWithComponent(
            {{CargoMaterial::ScrapMetal, 1.0}},
            prototypeComponent(
                "Salvaged Collection Scoop", ComponentFamily::CollectionScoop,
                0.45, 0.55, 6.0))
    };
    (void)field.add(ScoopDebrisId, std::move(scoop));

    SalvageObjectDefinition cables;
    cables.name = "Cable Harness";
    cables.sizeClass = DebrisSizeClass::Small;
    cables.state = crossingOrbit(7650.0, 0.08, 318.0, -1.0);
    cables.passYields = {
        materialYieldWithComponent(
            {{CargoMaterial::Cables, 1.0}},
            prototypeComponent(
                "Salvaged Cable Harness", ComponentFamily::Cables,
                0.45, 0.55, 1.5))
    };
    (void)field.add(CablesDebrisId, std::move(cables));

    SalvageObjectDefinition insulation;
    insulation.name = "Insulation Blanket";
    insulation.sizeClass = DebrisSizeClass::Small;
    insulation.state = crossingOrbit(7750.0, 0.10, 310.0, -1.0);
    insulation.passYields = {
        materialYieldWithComponent(
            {{CargoMaterial::Insulation, 1.0}},
            prototypeComponent(
                "Salvaged Insulation Blanket", ComponentFamily::Insulation,
                0.45, 0.55, 2.0))
    };
    (void)field.add(InsulationDebrisId, std::move(insulation));

    return field;
}

} // namespace orbit::core
