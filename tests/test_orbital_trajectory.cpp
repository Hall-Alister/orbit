#include "core/OrbitalTrajectory.h"
#include "core/OrbitalElements.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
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

OrbitalState circularState()
{
    const double radiusKm = 7000.0;
    const double speedKmPerSecond = std::sqrt(
        OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2 / radiusKm);
    return {{radiusKm, 0.0}, {0.0, speedKmPerSecond}};
}

PrototypeNavigationSettings shortBurnSettings()
{
    PrototypeNavigationSettings settings;
    settings.burnSteps = 240;
    return settings;
}

TransferPacingSettings oneSecondPacing()
{
    TransferPacingSettings settings;
    settings.minimumRealSeconds = 1.0;
    settings.maximumRealSeconds = 1.0;
    settings.referenceTransferSeconds = 1.0;
    return settings;
}

void testSamplesCircularOrbit()
{
    const auto path = sampleOrbitalPath(circularState(), 64);
    require(path.size() == 64, "circular orbit path has requested samples");
    for (const Vector2 &point : path) {
        require(point.isFinite(), "orbit sample is finite");
        require(std::abs(point.length() - 7000.0) < 1e-6,
                "circular orbit samples keep constant radius");
    }
    require(std::abs(path.front().x - 7000.0) < 1e-6
                && std::abs(path.front().y) < 1e-6,
            "circular path starts at the current position");
}

void testSamplesEllipseExtents()
{
    const OrbitalState ellipse{{7000.0, 0.0}, {0.0, 7.2}};
    const auto elements = calculateOrbitalElements(ellipse);
    require(elements && elements->isBound && elements->apoapsisDistanceKm,
            "test state is a bound ellipse");

    const auto path = sampleOrbitalPath(ellipse, 128);
    require(path.size() == 128, "elliptical orbit path has requested samples");

    double minimumRadius = 1e9;
    double maximumRadius = 0.0;
    for (const Vector2 &point : path) {
        const double radius = point.length();
        minimumRadius = std::min(minimumRadius, radius);
        maximumRadius = std::max(maximumRadius, radius);
    }
    require(std::abs(minimumRadius - elements->periapsisDistanceKm) < 1e-5,
            "orbit samples reach the periapsis");
    require(std::abs(maximumRadius - *elements->apoapsisDistanceKm) < 1e-5,
            "orbit samples reach the apoapsis");
}

void testRejectsNonBoundAndInvalidStates()
{
    const OrbitalState hyperbolic{{7000.0, 0.0}, {0.0, 12.0}};
    require(sampleOrbitalPath(hyperbolic, 64).empty(),
            "unbound state has no closed orbit path");
    require(sampleOrbitalPath(circularState(), 2).empty(),
            "fewer than three samples is rejected");
    require(sampleOrbitalPath({{0.0, 0.0}, {0.0, 0.0}}, 64).empty(),
            "invalid state has no orbit path");
}

void testBuildsPreviewWithoutMutatingActualState()
{
    const OrbitalState state = circularState();
    const PropellantTank tank(10.0, 5.0);
    const auto plans = buildPrototypeTransferPlans(
        state, tank, 1.0 / 120.0, shortBurnSettings(), oneSecondPacing());
    require(plans[0].available, "test transfer plan is available");

    const auto preview = buildPrototypeTransferPreview(
        state, tank, 1.0 / 120.0, plans[0], 64);
    require(preview.valid, "available plan builds a preview");
    require(preview.burnPathKm.size() >= 2,
            "preview contains the burn arc");
    require(std::abs(preview.burnPathKm.front().x - state.positionKm.x) < 1e-12
                && std::abs(preview.burnPathKm.front().y - state.positionKm.y) < 1e-12,
            "burn arc starts at the current satellite position");
    require(std::abs(preview.burnPathKm.back().x
                         - preview.finalState.positionKm.x) < 1e-12
                && std::abs(preview.burnPathKm.back().y
                         - preview.finalState.positionKm.y) < 1e-12,
            "burn arc ends at the preview final state");
    require(!preview.finalOrbitPathKm.empty(),
            "preview includes the resulting orbit path");
    require(preview.finalElements && preview.finalElements->eccentricity > 0.0,
            "preview final orbit has changed eccentricity");
    require(preview.finalElements->eccentricity > 0.0,
            "preview shows a non-circular result");

    require(tank.capacityKg() == 10.0 && tank.propellantMassKg() == 5.0,
            "preview does not consume actual propellant");
    require(state.positionKm.x == 7000.0 && state.positionKm.y == 0.0,
            "preview does not change the actual state");
}

void testUnavailablePlanHasNoPreview()
{
    const OrbitalState state = circularState();
    const PropellantTank tank(1.0, 0.01);
    const auto plans = buildPrototypeTransferPlans(
        state, tank, 1.0 / 120.0, shortBurnSettings(), oneSecondPacing());
    require(!plans[0].available, "plan is unavailable with low fuel");

    const auto preview = buildPrototypeTransferPreview(
        state, tank, 1.0 / 120.0, plans[0], 64);
    require(!preview.valid, "unavailable plan has no preview");
    require(preview.burnPathKm.empty() && preview.finalOrbitPathKm.empty(),
            "invalid preview supplies no paths");
}

} // namespace

int main()
{
    testSamplesCircularOrbit();
    testSamplesEllipseExtents();
    testRejectsNonBoundAndInvalidStates();
    testBuildsPreviewWithoutMutatingActualState();
    testUnavailablePlanHasNoPreview();

    std::cout << "All Orbit Janitor orbital-trajectory tests passed.\n";
    return EXIT_SUCCESS;
}
