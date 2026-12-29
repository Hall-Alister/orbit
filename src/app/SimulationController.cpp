#include "SimulationController.h"

#include <cmath>

#include <Qt>

namespace orbit::app {

namespace {
constexpr double InitialOrbitRadiusKm = 7000.0;
// Prototype engineering values for the navigation slice. These are not final
// tank capacity, mass, thrust, or fuel-balance decisions.
constexpr double PrototypeTankCapacityKg = 20.0;
constexpr double PrototypeInitialPropellantKg = 10.0;
}

SimulationController::SimulationController(QObject *parent)
    : QObject(parent)
    , runtime_(initialOrbit())
    , propellantTank_(PrototypeTankCapacityKg, PrototypeInitialPropellantKg)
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

core::PrototypeTransferPlan SimulationController::selectedTransferPlan() const noexcept
{
    const auto plans = core::buildPrototypeTransferPlans(
        runtime_.state(),
        propellantTank_,
        runtime_.fixedStepSeconds(),
        navigationSettings_,
        pacingSettings_);
    const auto count = static_cast<int>(plans.size());
    const int index = selectedTransferIndex_ >= 0 && selectedTransferIndex_ < count
        ? selectedTransferIndex_
        : 0;
    return plans[static_cast<std::size_t>(index)];
}

QString SimulationController::selectedTransferName() const
{
    switch (selectedTransferPlan().id) {
    case core::PrototypeTransferId::OutboundArc:
        return QStringLiteral("OUTBOUND ARC");
    case core::PrototypeTransferId::InboundArc:
        return QStringLiteral("INBOUND ARC");
    default:
        return QStringLiteral("UNKNOWN");
    }
}

QString SimulationController::selectedTransferDescription() const
{
    switch (selectedTransferPlan().id) {
    case core::PrototypeTransferId::OutboundArc:
        return QStringLiteral("RIGHT LATERAL BURN / PROTOTYPE ARC");
    case core::PrototypeTransferId::InboundArc:
        return QStringLiteral("LEFT LATERAL BURN / PROTOTYPE ARC");
    default:
        return QStringLiteral("NO PROTOTYPE PLAN");
    }
}

QString SimulationController::selectedTransferDirection() const
{
    switch (selectedTransferPlan().direction) {
    case core::LateralSteeringDirection::Right:
        return QStringLiteral("RIGHT");
    case core::LateralSteeringDirection::Left:
        return QStringLiteral("LEFT");
    case core::LateralSteeringDirection::None:
    default:
        return QStringLiteral("NONE");
    }
}

qulonglong SimulationController::selectedTransferSteps() const noexcept
{
    return static_cast<qulonglong>(selectedTransferPlan().simulationSteps);
}

double SimulationController::selectedTransferPropellantKg() const noexcept
{
    return selectedTransferPlan().propellantCostKg;
}

double SimulationController::selectedTransferRealSeconds() const noexcept
{
    return selectedTransferPlan().realDurationSeconds;
}

bool SimulationController::selectedTransferAvailable() const noexcept
{
    return selectedTransferPlan().available;
}

bool SimulationController::isTransferActive() const noexcept
{
    return transfer_.status() == core::PacedTransferExecution::Status::Running;
}

bool SimulationController::canCommitTransfer() const noexcept
{
    return state_ != State::Stowed && !isTransferActive()
        && selectedTransferPlan().available;
}

QString SimulationController::transferStateName(
    core::PacedTransferExecution::Status status)
{
    switch (status) {
    case core::PacedTransferExecution::Status::Running:
        return QStringLiteral("RUNNING");
    case core::PacedTransferExecution::Status::Completed:
        return QStringLiteral("COMPLETED");
    case core::PacedTransferExecution::Status::Aborted:
        return QStringLiteral("ABORTED");
    case core::PacedTransferExecution::Status::Idle:
    default:
        return QStringLiteral("IDLE");
    }
}

QString SimulationController::transferState() const
{
    return transferStateName(transfer_.status());
}

double SimulationController::transferProgress() const noexcept
{
    return transfer_.progress();
}

double SimulationController::propellantMassKg() const noexcept
{
    return propellantTank_.propellantMassKg();
}

double SimulationController::propellantCapacityKg() const noexcept
{
    return propellantTank_.capacityKg();
}

void SimulationController::selectPreviousTransfer()
{
    if (isTransferActive()) {
        return;
    }

    const int count = static_cast<int>(core::PrototypeTransferOptionCount);
    selectedTransferIndex_ = (selectedTransferIndex_ + count - 1) % count;
    emit navigationChanged();
}

void SimulationController::selectNextTransfer()
{
    if (isTransferActive()) {
        return;
    }

    const int count = static_cast<int>(core::PrototypeTransferOptionCount);
    selectedTransferIndex_ = (selectedTransferIndex_ + 1) % count;
    emit navigationChanged();
}

void SimulationController::commitSelectedTransfer()
{
    if (!canCommitTransfer()) {
        return;
    }

    const auto plan = selectedTransferPlan();
    if (!plan.available
        || !transfer_.start(plan.burns, runtime_, propellantTank_, pacingSettings_)) {
        emit navigationChanged();
        return;
    }

    clearSteering();
    emit navigationChanged();
}

void SimulationController::cancelTransfer()
{
    if (!transfer_.cancel(runtime_)) {
        return;
    }

    emit navigationChanged();
}

void SimulationController::resetPrototypeNavigationState() noexcept
{
    propellantTank_ = core::PropellantTank(
        PrototypeTankCapacityKg, PrototypeInitialPropellantKg);
    transfer_ = core::PacedTransferExecution{};
    selectedTransferIndex_ = 0;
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

    resetPrototypeNavigationState();
    clearSteering();
    elapsedTimer_.start();
    state_ = State::Running;
    timer_.start();
    emit stateChanged();
    emit telemetryChanged();
    emit navigationChanged();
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
    resetPrototypeNavigationState();
    clearSteering();
    state_ = State::Stowed;
    emit stateChanged();
    emit telemetryChanged();
    emit navigationChanged();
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

    const double elapsedSeconds =
        static_cast<double>(elapsedNanoseconds) / 1'000'000'000.0;

    if (transfer_.status() == core::PacedTransferExecution::Status::Running) {
        const auto beforeSteps = transfer_.elapsedSteps();
        const auto beforeStatus = transfer_.status();
        const auto completed = transfer_.advance(
            elapsedSeconds, runtime_, propellantTank_);
        if (completed > 0) {
            emit telemetryChanged();
        }
        if (transfer_.elapsedSteps() != beforeSteps
            || transfer_.status() != beforeStatus) {
            emit navigationChanged();
        }
    } else {
        const auto completed = runtime_.advance(elapsedSeconds);
        if (completed > 0) {
            emit telemetryChanged();
        }
    }

    if (runtime_.isFaulted()) {
        timer_.stop();
        elapsedTimer_.invalidate();
        state_ = State::Stowed;
        transfer_ = core::PacedTransferExecution{};
        clearSteering();
        emit stateChanged();
        emit telemetryChanged();
        emit navigationChanged();
    }
}

} // namespace orbit::app
