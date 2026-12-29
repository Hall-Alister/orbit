#include "SimulationController.h"

#include <QPointF>

#include <cmath>
#include <vector>

#include <Qt>

namespace orbit::app {

namespace {
constexpr double InitialOrbitRadiusKm = 7000.0;
// Prototype engineering values for the current flight slice. These are not
// final tank capacity, mass, thrust, fuel-flow, time-pacing, or balance
// decisions.
constexpr double PrototypeTankCapacityKg = 20.0;
constexpr double PrototypeInitialPropellantKg = 10.0;
constexpr double PrototypeCoastTimeScale = 30.0;
constexpr std::size_t CurrentOrbitPathSampleCount = 128;
constexpr std::size_t TransferPreviewSampleCount = 64;
constexpr double TrailPointSpacingKm = 30.0;
constexpr int MaximumTrailPoints = 128;
constexpr double PreviewRefreshSeconds = 0.5;
constexpr double RepresentationEpsilon = 1e-12;
}

SimulationController::SimulationController(QObject *parent)
    : QObject(parent)
    , runtime_(initialOrbit())
    , propellantTank_(PrototypeTankCapacityKg, PrototypeInitialPropellantKg)
    , manualFlight_(runtime_.fixedStepSeconds())
    , flightComputerMessage_(
          QStringLiteral("SATELLITE STOWED. PRESS SPACE TO DEPLOY. I WILL BE HERE."))
{
    // The timer schedules work; elapsed wall time is measured separately.
    timer_.setInterval(8);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, [this] { onTimerTick(); });

    refreshVisualization();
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

double SimulationController::coastTimeScale() const noexcept
{
    return PrototypeCoastTimeScale;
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

QString SimulationController::thrustState() const
{
    if (state_ == State::Stowed) {
        return QStringLiteral("STOWED");
    }
    if (state_ == State::Paused) {
        return isTransferActive()
            ? QStringLiteral("PAUSED / TRANSFER BURN")
            : QStringLiteral("PAUSED");
    }
    if (isTransferActive()) {
        return QStringLiteral("TRANSFER BURN");
    }
    if (manualFlight_.fuelExhausted()) {
        return QStringLiteral("NO PROPELLANT");
    }

    switch (flightCommands_.lateralSteering()) {
    case core::LateralSteeringDirection::Left:
        return QStringLiteral("MANUAL BURN / LEFT");
    case core::LateralSteeringDirection::Right:
        return QStringLiteral("MANUAL BURN / RIGHT");
    case core::LateralSteeringDirection::None:
    default:
        return QStringLiteral("COASTING");
    }
}

bool SimulationController::isManualBurnActive() const noexcept
{
    return state_ == State::Running
        && !isTransferActive()
        && flightCommands_.lateralSteering() != core::LateralSteeringDirection::None
        && !manualFlight_.fuelExhausted();
}

bool SimulationController::isManualFuelExhausted() const noexcept
{
    return manualFlight_.fuelExhausted();
}

QString SimulationController::flightComputerMessage() const
{
    return flightComputerMessage_;
}

double SimulationController::thrustAccelerationXKmPerSecondSquared() const noexcept
{
    return runtime_.thrustAcceleration().x;
}

double SimulationController::thrustAccelerationYKmPerSecondSquared() const noexcept
{
    return runtime_.thrustAcceleration().y;
}

void SimulationController::setSteering(core::LateralSteeringDirection direction)
{
    if (isTransferActive()
        && direction != core::LateralSteeringDirection::None) {
        return;
    }

    const QString before = steeringIntent();
    if (!flightCommands_.setLateralSteering(direction)) {
        return;
    }

    if (steeringIntent() != before) {
        emit steeringIntentChanged();
        emit flightStatusChanged();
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

void SimulationController::toggleSimulation()
{
    if (state_ == State::Stowed) {
        deploySatellite();
    } else if (state_ == State::Running) {
        pauseSimulation();
    } else {
        resumeSimulation();
    }
}

double SimulationController::satelliteXKm() const noexcept
{
    return runtime_.state().positionKm.x;
}

double SimulationController::satelliteYKm() const noexcept
{
    return runtime_.state().positionKm.y;
}

double SimulationController::satelliteVelocityXKmPerSecond() const noexcept
{
    return runtime_.state().velocityKmPerSecond.x;
}

double SimulationController::satelliteVelocityYKmPerSecond() const noexcept
{
    return runtime_.state().velocityKmPerSecond.y;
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

double SimulationController::propellantMassKg() const noexcept
{
    return propellantTank_.propellantMassKg();
}

double SimulationController::propellantCapacityKg() const noexcept
{
    return propellantTank_.capacityKg();
}

QVariantList SimulationController::toPointList(
    const std::vector<core::Vector2> &points)
{
    QVariantList result;
    result.reserve(static_cast<qsizetype>(points.size()));
    for (const core::Vector2 &point : points) {
        result.append(QPointF(point.x, point.y));
    }
    return result;
}

QVariantList SimulationController::currentOrbitPathKm() const
{
    return currentOrbitPathKm_;
}

QVariantList SimulationController::selectedTransferArcKm() const
{
    return selectedTransferArcKm_;
}

QVariantList SimulationController::selectedTransferOrbitKm() const
{
    return selectedTransferOrbitKm_;
}

QVariantList SimulationController::otherTransferArcKm() const
{
    return otherTransferArcKm_;
}

QVariantList SimulationController::otherTransferOrbitKm() const
{
    return otherTransferOrbitKm_;
}

QVariantList SimulationController::flightTrailKm() const
{
    return flightTrailKm_;
}

bool SimulationController::hasSelectedTransferPreview() const noexcept
{
    return hasSelectedTransferPreview_;
}

double SimulationController::selectedTransferPostEccentricity() const noexcept
{
    return selectedTransferPostEccentricity_;
}

double SimulationController::selectedTransferPostPeriapsisKm() const noexcept
{
    return selectedTransferPostPeriapsisKm_;
}

double SimulationController::selectedTransferPostApoapsisKm() const noexcept
{
    return selectedTransferPostApoapsisKm_;
}

bool SimulationController::hasSelectedTransferPostApoapsis() const noexcept
{
    return hasSelectedTransferPostApoapsis_;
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
    if (isTransferActive()) {
        return true;
    }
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

void SimulationController::setFlightComputerMessage(const QString &message)
{
    if (flightComputerMessage_ == message) {
        return;
    }
    flightComputerMessage_ = message;
    emit flightComputerMessageChanged();
}

void SimulationController::selectPreviousTransfer()
{
    if (isTransferActive()) {
        return;
    }

    const int count = static_cast<int>(core::PrototypeTransferOptionCount);
    selectedTransferIndex_ = (selectedTransferIndex_ + count - 1) % count;
    if (selectedTransferPlan().available) {
        setFlightComputerMessage(
            QStringLiteral("PROTOTYPE ARC SELECTED: %1. ENTER COMMITS; BACKSPACE ABORTS.")
                .arg(selectedTransferName()));
    } else {
        setFlightComputerMessage(
            QStringLiteral("PROTOTYPE ARC UNAVAILABLE: INSUFFICIENT PROPELLANT FOR %1.")
                .arg(selectedTransferName()));
    }
    refreshVisualization();
    emit navigationChanged();
}

void SimulationController::selectNextTransfer()
{
    if (isTransferActive()) {
        return;
    }

    const int count = static_cast<int>(core::PrototypeTransferOptionCount);
    selectedTransferIndex_ = (selectedTransferIndex_ + 1) % count;
    if (selectedTransferPlan().available) {
        setFlightComputerMessage(
            QStringLiteral("PROTOTYPE ARC SELECTED: %1. ENTER COMMITS; BACKSPACE ABORTS.")
                .arg(selectedTransferName()));
    } else {
        setFlightComputerMessage(
            QStringLiteral("PROTOTYPE ARC UNAVAILABLE: INSUFFICIENT PROPELLANT FOR %1.")
                .arg(selectedTransferName()));
    }
    refreshVisualization();
    emit navigationChanged();
}

void SimulationController::commitSelectedTransfer()
{
    if (!canCommitTransfer()) {
        return;
    }

    const auto plan = selectedTransferPlan();
    if (!plan.available) {
        return;
    }

    const auto preview = core::buildPrototypeTransferPreview(
        runtime_.state(),
        propellantTank_,
        runtime_.fixedStepSeconds(),
        plan,
        TransferPreviewSampleCount);

    clearSteering();
    if (!transfer_.start(plan.burns, runtime_, propellantTank_, pacingSettings_)) {
        emit navigationChanged();
        return;
    }

    activeTransferPreview_ = preview;
    hasActiveTransferPreview_ = preview.valid;
    manualFlight_.reset();
    previewRefreshAccumulatorSeconds_ = 0.0;
    setFlightComputerMessage(
        QStringLiteral("TRANSFER BURN RUNNING. MANUAL STEERING LOCKED UNTIL IT ENDS."));
    refreshVisualization();
    emit navigationChanged();
    emit flightStatusChanged();
}

void SimulationController::cancelTransfer()
{
    if (!transfer_.cancel(runtime_)) {
        return;
    }

    hasActiveTransferPreview_ = false;
    activeTransferPreview_ = core::TransferTrajectoryPreview{};
    manualFlight_.reset();
    previewRefreshAccumulatorSeconds_ = 0.0;
    setFlightComputerMessage(
        QStringLiteral("BURN ABORTED. REMAINING PROPELLANT PRESERVED."));
    refreshVisualization();
    emit navigationChanged();
    emit flightStatusChanged();
}

void SimulationController::resetPrototypeNavigationState() noexcept
{
    propellantTank_ = core::PropellantTank(
        PrototypeTankCapacityKg, PrototypeInitialPropellantKg);
    transfer_ = core::PacedTransferExecution{};
    selectedTransferIndex_ = 0;
    manualFlight_.reset();
    activeTransferPreview_ = core::TransferTrajectoryPreview{};
    hasActiveTransferPreview_ = false;
    previewRefreshAccumulatorSeconds_ = 0.0;
    resetTrail();
}

void SimulationController::resetTrail() noexcept
{
    flightTrailKm_.clear();
    hasLastTrailPoint_ = false;
    lastTrailPointKm_ = {};
}

void SimulationController::appendTrailPoint()
{
    if (!isDeployed()) {
        return;
    }

    const core::Vector2 position = runtime_.state().positionKm;
    if (hasLastTrailPoint_) {
        const double distanceKm = std::hypot(
            position.x - lastTrailPointKm_.x,
            position.y - lastTrailPointKm_.y);
        if (distanceKm < TrailPointSpacingKm) {
            return;
        }
    }

    flightTrailKm_.append(QPointF(position.x, position.y));
    while (flightTrailKm_.size() > MaximumTrailPoints) {
        flightTrailKm_.removeFirst();
    }
    lastTrailPointKm_ = position;
    hasLastTrailPoint_ = true;
}

void SimulationController::refreshVisualization()
{
    currentOrbitPathKm_ = toPointList(
        core::sampleOrbitalPath(runtime_.state(), CurrentOrbitPathSampleCount));

    auto applySelectedPreview = [this](const core::TransferTrajectoryPreview &preview) {
        if (!preview.valid) {
            selectedTransferArcKm_.clear();
            selectedTransferOrbitKm_.clear();
            hasSelectedTransferPreview_ = false;
            selectedTransferPostEccentricity_ = 0.0;
            selectedTransferPostPeriapsisKm_ = 0.0;
            selectedTransferPostApoapsisKm_ = 0.0;
            hasSelectedTransferPostApoapsis_ = false;
            return;
        }

        selectedTransferArcKm_ = toPointList(preview.burnPathKm);
        selectedTransferOrbitKm_ = toPointList(preview.finalOrbitPathKm);
        hasSelectedTransferPreview_ = true;
        if (preview.finalElements) {
            selectedTransferPostEccentricity_ = preview.finalElements->eccentricity;
            selectedTransferPostPeriapsisKm_ =
                preview.finalElements->periapsisDistanceKm;
            selectedTransferPostApoapsisKm_ =
                preview.finalElements->apoapsisDistanceKm.value_or(0.0);
            hasSelectedTransferPostApoapsis_ =
                preview.finalElements->apoapsisDistanceKm.has_value();
        } else {
            selectedTransferPostEccentricity_ = 0.0;
            selectedTransferPostPeriapsisKm_ = 0.0;
            selectedTransferPostApoapsisKm_ = 0.0;
            hasSelectedTransferPostApoapsis_ = false;
        }
    };

    if (isTransferActive()) {
        otherTransferArcKm_.clear();
        otherTransferOrbitKm_.clear();
        if (hasActiveTransferPreview_) {
            applySelectedPreview(activeTransferPreview_);
        } else {
            applySelectedPreview(core::TransferTrajectoryPreview{});
        }
    } else {
        const auto plans = core::buildPrototypeTransferPlans(
            runtime_.state(),
            propellantTank_,
            runtime_.fixedStepSeconds(),
            navigationSettings_,
            pacingSettings_);
        const int count = static_cast<int>(plans.size());
        const int selectedIndex =
            selectedTransferIndex_ >= 0 && selectedTransferIndex_ < count
                ? selectedTransferIndex_
                : 0;
        const int otherIndex = (selectedIndex + 1) % count;

        const auto selectedPreview = core::buildPrototypeTransferPreview(
            runtime_.state(),
            propellantTank_,
            runtime_.fixedStepSeconds(),
            plans[static_cast<std::size_t>(selectedIndex)],
            TransferPreviewSampleCount);
        const auto otherPreview = core::buildPrototypeTransferPreview(
            runtime_.state(),
            propellantTank_,
            runtime_.fixedStepSeconds(),
            plans[static_cast<std::size_t>(otherIndex)],
            TransferPreviewSampleCount);

        applySelectedPreview(selectedPreview);
        if (otherPreview.valid) {
            otherTransferArcKm_ = toPointList(otherPreview.burnPathKm);
            otherTransferOrbitKm_ = toPointList(otherPreview.finalOrbitPathKm);
        } else {
            otherTransferArcKm_.clear();
            otherTransferOrbitKm_.clear();
        }
    }

    emit visualizationChanged();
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

    const core::Vector2 initialPosition = runtime_.state().positionKm;
    flightTrailKm_.append(QPointF(initialPosition.x, initialPosition.y));
    lastTrailPointKm_ = initialPosition;
    hasLastTrailPoint_ = true;

    elapsedTimer_.start();
    state_ = State::Running;
    timer_.start();
    setFlightComputerMessage(
        QStringLiteral("ORBIT NOMINAL. HOLD A/D OR H/L TO BURN; USE [ AND ] TO INSPECT A PROTOTYPE TRANSFER. PROTOTYPE VALUES ARE PROVISIONAL."));
    refreshVisualization();
    emit stateChanged();
    emit telemetryChanged();
    emit navigationChanged();
    emit flightStatusChanged();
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
    setFlightComputerMessage(
        QStringLiteral("SIMULATION PAUSED. PRESS SPACE TO RESUME."));
    emit stateChanged();
    emit flightStatusChanged();
}

void SimulationController::resumeSimulation()
{
    if (state_ != State::Paused) {
        return;
    }

    elapsedTimer_.start();
    state_ = State::Running;
    timer_.start();
    setFlightComputerMessage(
        QStringLiteral("SIMULATION RESUMED. THE ORBIT DID NOT WAIT FOR YOU."));
    emit stateChanged();
    emit flightStatusChanged();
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
    setFlightComputerMessage(
        QStringLiteral("EXPEDITION STOWED. PRESS SPACE TO DEPLOY AGAIN."));
    refreshVisualization();
    emit stateChanged();
    emit telemetryChanged();
    emit navigationChanged();
    emit flightStatusChanged();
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

    const core::Vector2 previousThrust = runtime_.thrustAcceleration();
    bool telemetryDirty = false;
    bool navigationDirty = false;
    bool flightStatusDirty = false;
    bool previewRefreshed = false;

    if (transfer_.status() == core::PacedTransferExecution::Status::Running) {
        const auto beforeSteps = transfer_.elapsedSteps();
        const auto beforeStatus = transfer_.status();
        const auto completed = transfer_.advance(
            elapsedSeconds, runtime_, propellantTank_);
        if (completed > 0) {
            telemetryDirty = true;
            appendTrailPoint();
        }
        if (transfer_.elapsedSteps() != beforeSteps
            || transfer_.status() != beforeStatus) {
            navigationDirty = true;
        }
        if (transfer_.status() != core::PacedTransferExecution::Status::Running) {
            hasActiveTransferPreview_ = false;
            activeTransferPreview_ = core::TransferTrajectoryPreview{};
            manualFlight_.reset();
            previewRefreshAccumulatorSeconds_ = 0.0;
            if (transfer_.status()
                == core::PacedTransferExecution::Status::Completed) {
                setFlightComputerMessage(
                    QStringLiteral("BURN COMPLETE. ORBIT CONFIRMED; PROTOTYPE VALUES REMAIN PROVISIONAL."));
            } else {
                setFlightComputerMessage(
                    QStringLiteral("TRANSFER ABORTED. CHECK PROPELLANT AND ORBIT."));
            }
            refreshVisualization();
            previewRefreshed = true;
            navigationDirty = true;
            flightStatusDirty = true;
        }
    } else {
        const bool wasExhausted = manualFlight_.fuelExhausted();
        const auto result = manualFlight_.advance(
            elapsedSeconds,
            PrototypeCoastTimeScale,
            runtime_,
            propellantTank_,
            flightCommands_.lateralSteering(),
            navigationSettings_.thrustForceNewtons,
            navigationSettings_.propellantMassFlowKgPerSecond,
            navigationSettings_.nonPropellantSatelliteMassKg);
        if (result.stepsIntegrated > 0) {
            telemetryDirty = true;
            appendTrailPoint();
        }
        if (result.propellantUsedKg > 0.0) {
            telemetryDirty = true;
            navigationDirty = true;
        }
        if (manualFlight_.fuelExhausted() && !wasExhausted) {
            setFlightComputerMessage(
                QStringLiteral("PROPELLANT EMPTY. MANUAL THRUST OFFLINE; COASTING."));
            flightStatusDirty = true;
        }
    }

    const core::Vector2 currentThrust = runtime_.thrustAcceleration();
    if (std::abs(currentThrust.x - previousThrust.x) > RepresentationEpsilon
        || std::abs(currentThrust.y - previousThrust.y) > RepresentationEpsilon) {
        telemetryDirty = true;
        flightStatusDirty = true;
    }

    if (runtime_.isFaulted()) {
        timer_.stop();
        elapsedTimer_.invalidate();
        state_ = State::Stowed;
        transfer_ = core::PacedTransferExecution{};
        hasActiveTransferPreview_ = false;
        activeTransferPreview_ = core::TransferTrajectoryPreview{};
        manualFlight_.reset();
        clearSteering();
        setFlightComputerMessage(
            QStringLiteral("ORBITAL INTEGRATION FAULT. EXPEDITION STOWED."));
        refreshVisualization();
        emit stateChanged();
        emit telemetryChanged();
        emit navigationChanged();
        emit flightStatusChanged();
        return;
    }

    if (!previewRefreshed && transfer_.status()
            != core::PacedTransferExecution::Status::Running) {
        previewRefreshAccumulatorSeconds_ += elapsedSeconds;
        if (previewRefreshAccumulatorSeconds_ >= PreviewRefreshSeconds) {
            previewRefreshAccumulatorSeconds_ = 0.0;
            refreshVisualization();
        }
    }

    if (navigationDirty) {
        emit navigationChanged();
    }
    if (telemetryDirty) {
        emit telemetryChanged();
    }
    if (flightStatusDirty) {
        emit flightStatusChanged();
    }
}

} // namespace orbit::app
