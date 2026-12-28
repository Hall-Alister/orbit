#include "core/LateralSteering.h"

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

orbit::core::OrbitalState testState()
{
    return {{7000.0, 0.0}, {0.0, 7.5}};
}

void testLeftSteeringIsPerpendicularToTravel()
{
    using namespace orbit::core;
    constexpr double magnitude = 0.0002;
    const auto result = calculateLateralSteeringAcceleration(
        testState(), LateralSteeringDirection::Left, magnitude);

    require(result.has_value(), "left steering produces an acceleration");
    require(std::abs(result->x + magnitude) < 1e-12
                && std::abs(result->y) < 1e-12,
            "left is a counter-clockwise perpendicular to upward travel");
    require(std::abs(result->x * 0.0 + result->y * 7.5) < 1e-12,
            "lateral acceleration has no component along current velocity");
    require(std::abs(result->length() - magnitude) < 1e-12,
            "caller-configured acceleration magnitude is preserved");
}

void testRightSteeringOpposesLeft()
{
    using namespace orbit::core;
    const auto left = calculateLateralSteeringAcceleration(
        testState(), LateralSteeringDirection::Left, 0.0001);
    const auto right = calculateLateralSteeringAcceleration(
        testState(), LateralSteeringDirection::Right, 0.0001);

    require(left && right, "both steering directions are valid");
    require(std::abs(left->x + right->x) < 1e-12
                && std::abs(left->y + right->y) < 1e-12,
            "right acceleration is the exact opposite of left");
}

void testDirectionTracksVelocityOrientation()
{
    using namespace orbit::core;
    OrbitalState state{{0.0, 7000.0}, {-7.5, 0.0}};
    const auto left = calculateLateralSteeringAcceleration(
        state, LateralSteeringDirection::Left, 0.0003);

    require(left.has_value(), "steering works for a rotated velocity vector");
    require(std::abs(left->x) < 1e-12
                && std::abs(left->y - 0.0003) < 1e-12,
            "left direction rotates with the satellite's direction of travel");
}

void testNoInputProducesZeroAcceleration()
{
    using namespace orbit::core;
    const auto result = calculateLateralSteeringAcceleration(
        testState(), LateralSteeringDirection::None, 0.0001);

    require(result.has_value(), "neutral input is valid");
    require(result->x == 0.0 && result->y == 0.0,
            "neutral input produces no thrust acceleration");
}

void testInvalidInputsAreRejected()
{
    using namespace orbit::core;
    require(!calculateLateralSteeringAcceleration(
                testState(), LateralSteeringDirection::Left, -0.1),
            "negative acceleration magnitude is rejected");
    require(!calculateLateralSteeringAcceleration(
                testState(), LateralSteeringDirection::Left,
                std::numeric_limits<double>::infinity()),
            "infinite acceleration magnitude is rejected");

    OrbitalState stationary{{7000.0, 0.0}, {0.0, 0.0}};
    require(!calculateLateralSteeringAcceleration(
                stationary, LateralSteeringDirection::Left, 0.1),
            "non-zero lateral command needs a direction of travel");

    OrbitalState invalid{{7000.0, 0.0},
                         {std::numeric_limits<double>::quiet_NaN(), 1.0}};
    require(!calculateLateralSteeringAcceleration(
                invalid, LateralSteeringDirection::Right, 0.1),
            "non-finite orbital state is rejected");
}

} // namespace

int main()
{
    testLeftSteeringIsPerpendicularToTravel();
    testRightSteeringOpposesLeft();
    testDirectionTracksVelocityOrientation();
    testNoInputProducesZeroAcceleration();
    testInvalidInputsAreRejected();

    std::cout << "All Orbit Janitor lateral steering tests passed.\n";
    return EXIT_SUCCESS;
}
