#include "SimulationController.h"

namespace orbit::app {

SimulationController::SimulationController(QObject *parent)
    : QObject(parent)
{
}

double SimulationController::fixedStepHz() const noexcept
{
    return 1.0 / clock_.fixedStepSeconds();
}

double SimulationController::simulationTimeSeconds() const noexcept
{
    return clock_.simulatedSeconds();
}

qulonglong SimulationController::totalSteps() const noexcept
{
    return static_cast<qulonglong>(clock_.totalSteps());
}

void SimulationController::advanceFrame(double frameDeltaSeconds) noexcept
{
    if (clock_.advance(frameDeltaSeconds) > 0) {
        emit telemetryChanged();
    }
}

} // namespace orbit::app
