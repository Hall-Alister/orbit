#include "SimulationController.h"
#include <Qt>
namespace orbit::app {
SimulationController::SimulationController(QObject *parent) : QObject(parent)
{
    // The timer schedules work; elapsed wall time is measured separately.
    timer_.setInterval(8);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, [this] { onTimerTick(); });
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
QString SimulationController::state() const
{
    switch (state_) {
    case State::Running: return QStringLiteral("RUNNING");
    case State::Paused: return QStringLiteral("PAUSED");
    case State::Stopped:
    default: return QStringLiteral("STOPPED");
    }
}
bool SimulationController::isRunning() const noexcept { return state_ == State::Running; }
bool SimulationController::isPaused() const noexcept { return state_ == State::Paused; }
void SimulationController::startSimulation()
{
    if (state_ == State::Running) return;
    timer_.stop();
    clock_.reset();
    elapsedTimer_.start();
    state_ = State::Running;
    timer_.start();
    emit stateChanged();
    emit telemetryChanged();
}
void SimulationController::pauseSimulation()
{
    if (state_ != State::Running) return;
    timer_.stop();
    elapsedTimer_.invalidate();
    state_ = State::Paused;
    emit stateChanged();
}
void SimulationController::resumeSimulation()
{
    if (state_ != State::Paused) return;
    // A new baseline ensures time spent paused is never simulated.
    elapsedTimer_.start();
    state_ = State::Running;
    timer_.start();
    emit stateChanged();
}
void SimulationController::stopSimulation()
{
    if (state_ == State::Stopped && clock_.totalSteps() == 0) return;
    timer_.stop();
    elapsedTimer_.invalidate();
    clock_.reset();
    state_ = State::Stopped;
    emit stateChanged();
    emit telemetryChanged();
}
void SimulationController::onTimerTick()
{
    if (state_ != State::Running || !elapsedTimer_.isValid()) return;
    const qint64 elapsedNanoseconds = elapsedTimer_.nsecsElapsed();
    elapsedTimer_.start();
    if (elapsedNanoseconds <= 0) return;
    if (clock_.advance(static_cast<double>(elapsedNanoseconds) / 1'000'000'000.0) > 0)
        emit telemetryChanged();
}
} // namespace orbit::app
