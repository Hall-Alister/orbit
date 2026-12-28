#include "core/TransferPacing.h"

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

void testLongerTransfersTakeLonger()
{
    using namespace orbit::core;
    const auto shortTransfer = calculateTransferPacing(600.0);
    const auto mediumTransfer = calculateTransferPacing(86400.0);
    const auto longTransfer = calculateTransferPacing(604800.0);

    require(shortTransfer && mediumTransfer && longTransfer,
            "valid transfer durations produce pacing results");
    require(shortTransfer->realDurationSeconds
                < mediumTransfer->realDurationSeconds,
            "medium transfer takes longer than short transfer");
    require(mediumTransfer->realDurationSeconds
                < longTransfer->realDurationSeconds,
            "long transfer takes longer than medium transfer");
    require(std::abs(mediumTransfer->realDurationSeconds - 62.5) < 1e-12,
            "reference transfer maps to midpoint of default duration range");
}

void testDefaultPacingStaysWithinTwoMinutes()
{
    using namespace orbit::core;
    const auto shortTransfer = calculateTransferPacing(1.0);
    const auto veryLongTransfer = calculateTransferPacing(1e300);

    require(shortTransfer && veryLongTransfer,
            "finite positive durations produce results");
    require(shortTransfer->realDurationSeconds >= 5.0,
            "default minimum real duration is respected");
    require(veryLongTransfer->realDurationSeconds <= 120.0,
            "default maximum real duration is two minutes");
    require(veryLongTransfer->realDurationSeconds > 119.0,
            "very long transfer approaches the configured cap");
}

void testPlayerCanCustomisePacing()
{
    using namespace orbit::core;
    TransferPacingSettings settings;
    settings.minimumRealSeconds = 3.0;
    settings.maximumRealSeconds = 60.0;
    settings.referenceTransferSeconds = 3600.0;

    const auto result = calculateTransferPacing(3600.0, settings);
    require(result.has_value(), "custom pacing settings are accepted");
    require(std::abs(result->realDurationSeconds - 31.5) < 1e-12,
            "custom reference duration maps to custom midpoint");

    settings.maximumRealSeconds = 121.0;
    require(!settings.isValid(),
            "player setting cannot increase cap above two minutes");
}

void testSimulationRateMatchesTransferDuration()
{
    using namespace orbit::core;
    constexpr double transferSeconds = 7200.0;
    const auto result = calculateTransferPacing(transferSeconds);

    require(result.has_value(), "valid transfer produces rate");
    require(std::abs(
                result->simulationSecondsPerRealSecond
                    * result->realDurationSeconds
                    - transferSeconds) < 1e-9,
            "simulation rate covers the full physical transfer duration");
}

void testInvalidInputsAreRejected()
{
    using namespace orbit::core;
    require(!calculateTransferPacing(0.0), "zero transfer duration is rejected");
    require(!calculateTransferPacing(-10.0), "negative transfer duration is rejected");
    require(!calculateTransferPacing(
                std::numeric_limits<double>::infinity()),
            "infinite transfer duration is rejected");

    TransferPacingSettings invalid;
    invalid.minimumRealSeconds = 0.0;
    require(!calculateTransferPacing(1000.0, invalid),
            "invalid minimum real duration is rejected");

    invalid = {};
    invalid.referenceTransferSeconds =
        std::numeric_limits<double>::quiet_NaN();
    require(!calculateTransferPacing(1000.0, invalid),
            "non-finite reference duration is rejected");
}

} // namespace

int main()
{
    testLongerTransfersTakeLonger();
    testDefaultPacingStaysWithinTwoMinutes();
    testPlayerCanCustomisePacing();
    testSimulationRateMatchesTransferDuration();
    testInvalidInputsAreRejected();

    std::cout << "All Orbit Janitor transfer-pacing tests passed.\n";
    return EXIT_SUCCESS;
}
