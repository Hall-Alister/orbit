#include "SimulationController.h"

#include <QPointF>
#include <QVariant>

#include <cmath>
#include <string>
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
// Prototype coast time acceleration. The owner asked for faster time
// progression than 30x (D-089); 120x is a provisional value.
constexpr double PrototypeCoastTimeScale = 120.0;
constexpr std::size_t CurrentOrbitPathSampleCount = 128;
constexpr std::size_t TransferPreviewSampleCount = 64;
constexpr double TrailPointSpacingKm = 30.0;
constexpr int MaximumTrailPoints = 128;
constexpr double PreviewRefreshSeconds = 0.5;
constexpr double SalvagePresentationIntervalSeconds = 1.0 / 30.0;
constexpr double SalvageNotifyIntervalSeconds = 0.2;
constexpr double RepresentationEpsilon = 1e-12;

QString componentFamilyLabel(core::ComponentFamily family)
{
    switch (family) {
    case core::ComponentFamily::Cpu:
        return QStringLiteral("CPU");
    case core::ComponentFamily::Battery:
        return QStringLiteral("BATTERY");
    case core::ComponentFamily::SolarPanel:
        return QStringLiteral("SOLAR PANEL");
    case core::ComponentFamily::Insulation:
        return QStringLiteral("INSULATION");
    case core::ComponentFamily::Thruster:
        return QStringLiteral("THRUSTER");
    case core::ComponentFamily::FuelTank:
        return QStringLiteral("FUEL TANK");
    case core::ComponentFamily::CollectionScoop:
        return QStringLiteral("COLLECTION SCOOP");
    case core::ComponentFamily::Frame:
        return QStringLiteral("FRAME");
    case core::ComponentFamily::Cables:
        return QStringLiteral("CABLES");
    case core::ComponentFamily::Pdu:
        return QStringLiteral("PDU");
    default:
        return QStringLiteral("UNKNOWN");
    }
}
}

SimulationController::SimulationController(QObject *parent)
    : QObject(parent)
    , runtime_(initialOrbit())
    , propellantTank_(PrototypeTankCapacityKg, PrototypeInitialPropellantKg)
    , manualFlight_(runtime_.fixedStepSeconds())
    , salvageSettings_()
    , cargoHold_(salvageSettings_.cargoCapacityKg)
    , salvageField_(core::buildPrototypeSalvageField())
    , flightComputerMessage_(
          QStringLiteral("SATELLITE STOWED. PRESS SPACE TO DEPLOY. I WILL BE HERE."))
{
    // The timer schedules work; elapsed wall time is measured separately.
    timer_.setInterval(8);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, [this] { onTimerTick(); });

    refreshVisualization();
    updateSalvagePresentation();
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

double SimulationController::captureRadiusKm() const noexcept
{
    return salvageSettings_.captureRadiusKm;
}

double SimulationController::cargoCapacityKg() const noexcept
{
    return cargoHold_.capacityKg();
}

double SimulationController::cargoMassKg() const noexcept
{
    return cargoHold_.totalMassKg();
}

double SimulationController::cargoRemainingKg() const noexcept
{
    return cargoHold_.remainingCapacityKg();
}

double SimulationController::totalSatelliteMassKg() const noexcept
{
    return navigationSettings_.nonPropellantSatelliteMassKg
        + cargoHold_.totalMassKg()
        + propellantTank_.propellantMassKg();
}

QVariantList SimulationController::debrisContacts() const
{
    return debrisContacts_;
}

QVariantList SimulationController::cargoMaterialEntries() const
{
    return cargoMaterialEntries_;
}

QVariantList SimulationController::cargoComponentEntries() const
{
    return cargoComponentEntries_;
}

QString SimulationController::nearestDebrisName() const
{
    return nearestDebrisName_;
}

double SimulationController::nearestDebrisDistanceKm() const noexcept
{
    return nearestDebrisDistanceKm_;
}

QString SimulationController::nearestDebrisDetail() const
{
    return nearestDebrisDetail_;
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
        flightNavigationSettings(),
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

core::PrototypeNavigationSettings
SimulationController::flightNavigationSettings() const noexcept
{
    core::PrototypeNavigationSettings settings = navigationSettings_;
    settings.nonPropellantSatelliteMassKg += cargoHold_.totalMassKg();
    return settings;
}

void SimulationController::resetPrototypeNavigationState()
{
    propellantTank_ = core::PropellantTank(
        PrototypeTankCapacityKg, PrototypeInitialPropellantKg);
    transfer_ = core::PacedTransferExecution{};
    selectedTransferIndex_ = 0;
    manualFlight_.reset();
    cargoHold_.clear();
    salvageField_ = core::buildPrototypeSalvageField();
    activeTransferPreview_ = core::TransferTrajectoryPreview{};
    hasActiveTransferPreview_ = false;
    previewRefreshAccumulatorSeconds_ = 0.0;
    salvagePresentationAccumulatorSeconds_ = 0.0;
    salvageNotifyAccumulatorSeconds_ = 0.0;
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
            flightNavigationSettings(),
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

void SimulationController::updateSalvagePresentation()
{
    const auto snapshots =
        salvageField_.contacts(runtime_.state().positionKm);
    QVariantList contacts;
    contacts.reserve(static_cast<qsizetype>(snapshots.size()));
    bool hasNearest = false;
    QString nearestName;
    QString nearestDetail;
    double nearestDistance = 0.0;

    for (const auto &snapshot : snapshots) {
        const bool isLarge =
            snapshot.sizeClass == core::DebrisSizeClass::Large;
        const QString name = QString::fromStdString(snapshot.name);
        const double progress = snapshot.passesRequired > 0
            ? static_cast<double>(snapshot.passesCompleted)
                / static_cast<double>(snapshot.passesRequired)
            : 0.0;
        const QString detail = isLarge
            ? QStringLiteral("LARGE / %1 OF %2 PASSES")
                  .arg(snapshot.passesCompleted)
                  .arg(snapshot.passesRequired)
            : QStringLiteral("SMALL / 1 PASS");

        QVariantMap map;
        map.insert(
            QStringLiteral("id"),
            QVariant::fromValue<qulonglong>(snapshot.id));
        map.insert(QStringLiteral("name"), name);
        map.insert(QStringLiteral("xKm"), snapshot.positionKm.x);
        map.insert(QStringLiteral("yKm"), snapshot.positionKm.y);
        map.insert(QStringLiteral("distanceKm"), snapshot.distanceKm);
        map.insert(QStringLiteral("isSmall"), !isLarge);
        map.insert(QStringLiteral("isLarge"), isLarge);
        map.insert(QStringLiteral("passesCompleted"), snapshot.passesCompleted);
        map.insert(QStringLiteral("passesRequired"), snapshot.passesRequired);
        map.insert(QStringLiteral("progress"), progress);
        map.insert(QStringLiteral("isInRange"), snapshot.inCaptureEnvelope);
        map.insert(QStringLiteral("detail"), detail);
        contacts.append(map);

        if (!hasNearest || snapshot.distanceKm < nearestDistance) {
            hasNearest = true;
            nearestName = name;
            nearestDetail = detail;
            nearestDistance = snapshot.distanceKm;
        }
    }
    debrisContacts_ = contacts;
    nearestDebrisName_ = nearestName;
    nearestDebrisDetail_ = nearestDetail;
    nearestDebrisDistanceKm_ = hasNearest ? nearestDistance : 0.0;

    QVariantList materials;
    for (const core::CargoMaterialEntry &entry : cargoHold_.materials()) {
        QVariantMap map;
        map.insert(
            QStringLiteral("name"),
            QString::fromStdString(
                std::string(core::cargoMaterialName(entry.material))));
        map.insert(QStringLiteral("massKg"), entry.massKg);
        materials.append(map);
    }
    cargoMaterialEntries_ = materials;

    QVariantList components;
    for (const core::ComponentState &component
         : cargoHold_.components().components()) {
        QVariantMap map;
        map.insert(
            QStringLiteral("name"),
            QString::fromStdString(component.definitionId));
        map.insert(QStringLiteral("massKg"), component.massKg);
        map.insert(
            QStringLiteral("family"),
            componentFamilyLabel(component.family));
        map.insert(
            QStringLiteral("detail"),
            QStringLiteral("%1 / QUALITY %2 / CONDITION %3%")
                .arg(componentFamilyLabel(component.family))
                .arg(component.quality, 0, 'f', 2)
                .arg(component.condition * 100.0, 0, 'f', 0));
        components.append(map);
    }
    cargoComponentEntries_ = components;
}

void SimulationController::handleSalvageEvents(
    const std::vector<core::SalvageEvent> &events)
{
    QString message;
    for (const core::SalvageEvent &event : events) {
        const QString name = QString::fromStdString(event.name);
        const QString mass = QString::number(event.chunkMassKg, 'f', 2);
        const QString componentSuffix = event.includesComponent
            ? QStringLiteral(" / COMPONENT")
            : QString();

        switch (event.type) {
        case core::SalvageEvent::Type::SmallRecovered:
            message = QStringLiteral(
                "SALVAGE RECOVERED: %1 / +%2 KG%3. CARGO UNSECURED UNTIL DOCKING.")
                .arg(name).arg(mass).arg(componentSuffix);
            break;
        case core::SalvageEvent::Type::LargeChunkRecovered:
            message = QStringLiteral(
                "LARGE DEBRIS: %1 / PASS %2 OF %3 / +%4 KG%5. LEAVE ENVELOPE AND PASS AGAIN.")
                .arg(name)
                .arg(event.passesCompleted)
                .arg(event.passesRequired)
                .arg(mass)
                .arg(componentSuffix);
            break;
        case core::SalvageEvent::Type::LargeCompleted:
            message = QStringLiteral(
                "LARGE DEBRIS RECOVERED: %1 / +%2 KG%3. CARGO UNSECURED UNTIL DOCKING.")
                .arg(name).arg(mass).arg(componentSuffix);
            break;
        case core::SalvageEvent::Type::CargoFull:
            message = QStringLiteral(
                "CARGO LIMIT REACHED. CANNOT RECOVER %1 YET (%2 KG CHUNK).")
                .arg(name).arg(mass);
            break;
        }
    }
    if (!message.isEmpty()) {
        setFlightComputerMessage(message);
    }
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
        QStringLiteral("ORBIT NOMINAL. A/D OR H/L BURNS. [ ] SELECTS A PROTOTYPE ARC. FLY THROUGH DEBRIS TO SALVAGE; LARGE WRECKS NEED MULTIPLE PASSES."));
    refreshVisualization();
    updateSalvagePresentation();
    emit stateChanged();
    emit telemetryChanged();
    emit navigationChanged();
    emit flightStatusChanged();
    emit salvageChanged();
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
    updateSalvagePresentation();
    emit stateChanged();
    emit telemetryChanged();
    emit navigationChanged();
    emit flightStatusChanged();
    emit salvageChanged();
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
    std::uint32_t stepsThisTick = 0;
    const bool transferBranchActive =
        transfer_.status() == core::PacedTransferExecution::Status::Running;

    if (transferBranchActive) {
        const auto beforeSteps = transfer_.elapsedSteps();
        const auto beforeStatus = transfer_.status();
        const auto completed = transfer_.advance(
            elapsedSeconds, runtime_, propellantTank_);
        stepsThisTick = completed;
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
        const auto flightSettings = flightNavigationSettings();
        const bool wasExhausted = manualFlight_.fuelExhausted();
        const auto result = manualFlight_.advance(
            elapsedSeconds,
            PrototypeCoastTimeScale,
            runtime_,
            propellantTank_,
            flightCommands_.lateralSteering(),
            flightSettings.thrustForceNewtons,
            flightSettings.propellantMassFlowKgPerSecond,
            flightSettings.nonPropellantSatelliteMassKg);
        stepsThisTick = result.stepsIntegrated;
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

    if (stepsThisTick > 0) {
        (void)salvageField_.advanceFixedSteps(
            stepsThisTick, runtime_.fixedStepSeconds());

        // Passive collection runs during ordinary/manual flight. Automatic
        // transfer burns keep the current cargo mass and burn sequence fixed.
        if (!transferBranchActive) {
            std::vector<core::SalvageEvent> events;
            if (salvageField_.processCapturePasses(
                    runtime_.state(),
                    salvageSettings_.captureRadiusKm,
                    cargoHold_,
                    events)
                && !events.empty()) {
                handleSalvageEvents(events);
                updateSalvagePresentation();
                salvagePresentationAccumulatorSeconds_ = 0.0;
                salvageNotifyAccumulatorSeconds_ = 0.0;
                emit salvageChanged();
                telemetryDirty = true;
                refreshVisualization();
                previewRefreshed = true;
            }
        }

        salvagePresentationAccumulatorSeconds_ += elapsedSeconds;
        salvageNotifyAccumulatorSeconds_ += elapsedSeconds;
        if (salvagePresentationAccumulatorSeconds_
            >= SalvagePresentationIntervalSeconds) {
            salvagePresentationAccumulatorSeconds_ = 0.0;
            updateSalvagePresentation();
        }
        if (salvageNotifyAccumulatorSeconds_ >= SalvageNotifyIntervalSeconds) {
            salvageNotifyAccumulatorSeconds_ = 0.0;
            emit salvageChanged();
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
        resetPrototypeNavigationState();
        clearSteering();
        setFlightComputerMessage(
            QStringLiteral("ORBITAL INTEGRATION FAULT. EXPEDITION STOWED."));
        refreshVisualization();
        updateSalvagePresentation();
        emit stateChanged();
        emit telemetryChanged();
        emit navigationChanged();
        emit flightStatusChanged();
        emit salvageChanged();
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
