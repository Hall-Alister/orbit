#include "core/SimulationClock.h"
#include "core/Vector2.h"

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

void testVectorMath()
{
    using orbit::core::Vector2;
    const Vector2 a{3.0, 4.0};
    const Vector2 b{1.0, 2.0};

    require((a + b).x == 4.0 && (a + b).y == 6.0, "vector addition");
    require((a - b).x == 2.0 && (a - b).y == 2.0, "vector subtraction");
    require(a.lengthSquared() == 25.0, "squared magnitude");
    require(std::abs(a.length() - 5.0) < 1e-12, "magnitude");
    require(std::abs(a.normalized().length() - 1.0) < 1e-12, "normalization");
    require(Vector2{}.normalized().lengthSquared() == 0.0, "zero vector normalization");
    require(a.isFinite(), "finite vector");
}

void testFixedStepClock()
{
    using orbit::core::SimulationClock;
    SimulationClock clock;
    const auto steps = clock.advance(1.0 / 60.0);

    require(steps == 2, "60 Hz frame produces two 120 Hz simulation steps");
    require(clock.totalSteps() == 2, "total step count");
    require(std::abs(clock.simulatedSeconds() - (1.0 / 60.0)) < 1e-12,
            "simulated time follows fixed steps");
    require(clock.interpolationAlpha() >= 0.0 && clock.interpolationAlpha() < 1.0,
            "interpolation alpha remains in range");

    require(clock.advance(0.0) == 0, "zero frame delta is ignored");
    require(clock.advance(-1.0) == 0, "negative frame delta is ignored");
    require(clock.advance(std::nan("")) == 0, "non-finite frame delta is ignored");

    clock.reset();
    require(clock.totalSteps() == 0, "reset clears step count");
    require(clock.simulatedSeconds() == 0.0, "reset clears simulated time");
    require(clock.interpolationAlpha() == 0.0, "reset clears accumulator");
}

void testClockCatchUpIsBounded()
{
    using orbit::core::SimulationClock;
    SimulationClock clock(0.01, 1.0, 3);
    const auto steps = clock.advance(0.5);

    require(steps == 3, "catch-up work is capped per frame");
    require(clock.totalSteps() == 3, "capped steps are counted");
    require(clock.interpolationAlpha() >= 0.0 && clock.interpolationAlpha() < 1.0,
            "discarded backlog leaves a valid interpolation remainder");
}

void testClockRejectsInvalidConfiguration()
{
    using orbit::core::SimulationClock;
    SimulationClock clock(
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        0
    );

    require(std::abs(clock.fixedStepSeconds() - (1.0 / 120.0)) < 1e-12,
            "invalid fixed step falls back to default");
    require(clock.advance(1.0 / 60.0) == 2,
            "invalid clock configuration still permits normal updates");
}

} // namespace

int main()
{
    testVectorMath();
    testFixedStepClock();
    testClockCatchUpIsBounded();
    testClockRejectsInvalidConfiguration();

    std::cout << "All Orbit Janitor core tests passed.\n";
    return EXIT_SUCCESS;
}
