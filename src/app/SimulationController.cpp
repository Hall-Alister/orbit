#include "SimulationController.h"

#include <cmath>

#include <Qt>

namespace orbit::app {

namespace {
constexpr double InitialOrbitRadiusKm = 7000.0;
}

SimulationController::SimulationController(QObject *parent)
    : QObject(parent)
    , runtime_(initialOrbit())
{
    // The timer schedules work; elapsed wall time is measured separately.
    timer_.setInterval(8);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, [this] { onTimerTick(); });
}

core::OrbitalState SimulationController::initialOrbit() noexcept
{
    const double speed = std::sqrt(
        core::OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2
        / InitialOrbitRadiusKm);
    return {{InitialOrbitRadiusKm, 0.0}, {0.0, speed}};
}

double SimulationController::fixedStepHz() const noexcept
{
    return 1.0 / runtime_.fixedStepSeconds();
}

double SimulationController::simulationTimeSeconds() const noexcept
{
    return runtime_.simulatedSeconds();
}

qulonglong SimulationController::totalSteps() const noexcept
{
    return static_cast<qulonglong>(runtime_.totalSteps());
}

QString SimulationController::state() const
{
    switch (state_) {
    case State::Running: return QStringLiteral("RUNNING");
    case State::Paused: return QStringLiteral("PAUSED");
    case State::Stowed:
    default: return QStringLiteral("STOWED");
    }
}

bool SimulationController::isRunning() const noexcept
{
    return state_ == State::Running;
}

bool SimulationController::isPaused() const noexcept
{
    return state_ == State::Paused;
}

bool SimulationController::isDeployed() const noexcept
{
    return state_ != State::Stowed;
}

QString SimulationController::steeringIntent() const
{
    switch (flightCommands_.lateralSteering()) {
    case core::LateralSteeringDirection::Left:
        return QStringLiteral("LEFT");
    case core::LateralSteeringDirection::Right:
        return QStringLiteral("RIGHT");
    case core::LateralSteeringDirection::None:
    default:
        return QStringLiteral("NEUTRAL");
    }
}

void SimulationController::setSteering(core::LateralSteeringDirection direction)
{
    const QString before = steeringIntent();
    if (!flightCommands_.setLateralSteering(direction)) {
        return;
    }

    if (steeringIntent() != before) {
        emit steeringIntentChanged();
    }
}

void SimulationController::setSteeringLeft()
{
    setSteering(core::LateralSteeringDirection::Left);
}

void SimulationController::setSteeringRight()
{
    setSteering(core::LateralSteeringDirection::Right);
}

void SimulationController::clearSteering()
{
    setSteering(core::LateralSteeringDirection::None);
}

double SimulationController::satelliteXKm() const noexcept
{
    return runtime_.state().positionKm.x;
}

double SimulationController::satelliteYKm() const noexcept
{
    return runtime_.state().positionKm.y;
}

double SimulationController::orbitalRadiusKm() const noexcept
{
    return std::hypot(satelliteXKm(), satelliteYKm());
}

double SimulationController::speedKmPerSecond() const noexcept
{
    const auto velocity = runtime_.state().velocityKmPerSecond;
    return std::hypot(velocity.x, velocity.y);
}

double SimulationController::eccentricity() const noexcept
{
    const auto elements = core::calculateOrbitalElements(runtime_.state());
    return elements ? elements->eccentricity : 0.0;
}

double SimulationController::periapsisDistanceKm() const noexcept
{
    const auto elements = core::calculateOrbitalElements(runtime_.state());
    return elements ? elements->periapsisDistanceKm : 0.0;
}

double SimulationController::apoapsisDistanceKm() const noexcept
{
    const auto elements = core::calculateOrbitalElements(runtime_.state());
    return elements && elements->apoapsisDistanceKm ? *elements->apoapsisDistanceKm : 0.0;
}

bool SimulationController::hasApoapsis() const noexcept
{
    const auto elements = core::calculateOrbitalElements(runtime_.state());
    return elements && elements->apoapsisDistanceKm.has_value();
}

double SimulationController::orbitalPeriodSeconds() const noexcept
{
    const auto elements = core::calculateOrbitalElements(runtime_.state());
    return elements && elements->orbitalPeriodSeconds ? *elements->orbitalPeriodSeconds : 0.0;
}

bool SimulationController::hasOrbitalPeriod() const noexcept
{
    const auto elements = core::calculateOrbitalElements(runtime_.state());
    return elements && elements->orbitalPeriodSeconds.has_value();
}

void SimulationController::deploySatellite()
{
    if (state_ == State::Running) {
        return;
    }

    timer_.stop();
    if (!runtime_.reset(initialOrbit())) {
        return;
    }

    clearSteering();
    elapsedTimer_.start();
    state_ = State::Running;
    timer_.start();
    emit stateChanged();
    emit telemetryChanged();
}

void SimulationController::startSimulation()
{
    deploySatellite();
}

void SimulationController::pauseSimulation()
{
    if (state_ != State::Running) {
        return;
    }

    timer_.stop();
    elapsedTimer_.invalidate();
    state_ = State::Paused;
    emit stateChanged();
}

void SimulationController::resumeSimulation()
{
    if (state_ != State::Paused) {
        return;
    }

    elapsedTimer_.start();
    state_ = State::Running;
    timer_.start();
    emit stateChanged();
}

void SimulationController::stopSimulation()
{
    if (state_ == State::Stowed && runtime_.totalSteps() == 0) {
        clearSteering();
        return;
    }

    timer_.stop();
    elapsedTimer_.invalidate();
    if (!runtime_.reset(initialOrbit())) {
        return;
    }
    clearSteering();
    state_ = State::Stowed;
    emit stateChanged();
    emit telemetryChanged();
}

void SimulationController::onTimerTick()
{
    if (state_ != State::Running || !elapsedTimer_.isValid()) {
        return;
    }

    const qint64 elapsedNanoseconds = elapsedTimer_.nsecsElapsed();
    elapsedTimer_.start();
    if (elapsedNanoseconds <= 0) {
        return;
    }

    const auto completed = runtime_.advance(
        static_cast<double>(elapsedNanoseconds) / 1'000'000'000.0);
    if (completed > 0) {
        emit telemetryChanged();
    }

    if (runtime_.isFaulted()) {
        timer_.stop();
        elapsedTimer_.invalidate();
        state_ = State::Stowed;
        clearSteering();
        emit stateChanged();
        emit telemetryChanged();
    }
}

} // namespace orbit::app
