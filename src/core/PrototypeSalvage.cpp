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

OrbitalState circularOrbit(double radiusKm, double angleRadians) noexcept
{
    const double speed = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2
        / radiusKm);
    return {
        {radiusKm * std::cos(angleRadians), radiusKm * std::sin(angleRadians)},
        {-speed * std::sin(angleRadians), speed * std::cos(angleRadians)}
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
    panelShard.state = circularOrbit(7000.0, 0.0);
    panelShard.passYields = {
        materialYield({
            {CargoMaterial::ScrapMetal, 2.5},
            {CargoMaterial::Electronics, 1.0},
        })
    };
    (void)field.add(SmallPanelShardId, std::move(panelShard));

    // A second small object with a component; its 6,700 km circular orbit
    // gradually catches the satellite's 7,000 km orbit.
    SalvageObjectDefinition avionics;
    avionics.name = "Avionics Module";
    avionics.sizeClass = DebrisSizeClass::Small;
    avionics.state = circularOrbit(6700.0, -0.06);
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
    truss.state = circularOrbit(7300.0, 0.06);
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
    batteryCask.state = circularOrbit(6800.0, -0.08);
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

    return field;
}

} // namespace orbit::core
