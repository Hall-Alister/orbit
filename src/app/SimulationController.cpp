#include "SimulationController.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QPointF>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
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

// One automatic save plus one backup snapshot (D-118). The optional
// ORBIT_JANITOR_SAVE_DIR environment variable lets tests use a temporary
// directory.
QString saveDirectory()
{
    const QString overrideDirectory =
        qEnvironmentVariable("ORBIT_JANITOR_SAVE_DIR");
    if (!overrideDirectory.isEmpty()) {
        return overrideDirectory;
    }
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString saveFilePath()
{
    return saveDirectory() + QStringLiteral("/campaign.save");
}

QString backupFilePath()
{
    return saveDirectory() + QStringLiteral("/campaign.backup");
}

// A campaign save is text. Reject anything larger than 1 MiB so a corrupt or
// hostile local file cannot make the application allocate without bound.
constexpr qint64 MaximumSaveFileBytes = 1024 * 1024;

bool readSaveFileBytes(const QString &path, QByteArray *data)
{
    QFile file(path);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return false;
    }
    if (file.size() <= 0 || file.size() > MaximumSaveFileBytes) {
        return false;
    }
    *data = file.read(MaximumSaveFileBytes + 1);
    return !data->isEmpty() && data->size() <= MaximumSaveFileBytes;
}

bool writeFileAtomically(const QString &path, const QByteArray &data)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    const qint64 written = file.write(data);
    if (written != data.size()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

QString materialLabel(core::CargoMaterial material)
{
    return QString::fromStdString(std::string(core::cargoMaterialName(material)));
}

QString componentDisplayName(const core::ComponentState &component)
{
    const core::ComponentDefinition *definition =
        core::findComponentDefinition(component.definitionId);
    if (definition != nullptr) {
        return QString::fromStdString(std::string(definition->displayName));
    }
    return QString::fromStdString(component.definitionId);
}

QString repairMaterialList(const std::vector<core::CargoMaterial> &materials)
{
    QStringList names;
    for (const core::CargoMaterial material : materials) {
        names << materialLabel(material).toUpper();
    }
    return names.join(QStringLiteral(" OR "));
}

QString repairSizeGainText(core::RepairSize size)
{
    return QStringLiteral("%1%")
        .arg(core::repairConditionGain(size) * 100.0, 0, 'f', 0);
}

QString materialCostList(
    const std::vector<core::MaterialCost> &recipe,
    const core::BaseStorage &storage)
{
    QStringList costs;
    QStringList have;
    for (const core::MaterialCost &cost : recipe) {
        costs << QStringLiteral("%1 KG %2")
            .arg(cost.massKg, 0, 'f', 1)
            .arg(materialLabel(cost.material).toUpper());
        have << QStringLiteral("%1 KG")
            .arg(storage.materialMassKg(cost.material), 0, 'f', 1);
    }
    return QStringLiteral("COSTS %1 (HAVE %2)")
        .arg(costs.join(QStringLiteral(" + ")),
             have.join(QStringLiteral(" / ")));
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
    refreshStationMenu();
    updateBasePowerPresentation();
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
    case State::Docked: return QStringLiteral("DOCKED");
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
    return state_ == State::Running || state_ == State::Paused;
}

bool SimulationController::isDocked() const noexcept
{
    return state_ == State::Docked;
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
        Q_EMIT steeringIntentChanged();
        Q_EMIT flightStatusChanged();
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
        launchExpedition();
    } else if (state_ == State::Running) {
        pauseSimulation();
    } else if (state_ == State::Paused) {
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
    Q_EMIT flightComputerMessageChanged();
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
    Q_EMIT navigationChanged();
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
    Q_EMIT navigationChanged();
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
        Q_EMIT navigationChanged();
        return;
    }

    activeTransferPreview_ = preview;
    hasActiveTransferPreview_ = preview.valid;
    manualFlight_.reset();
    previewRefreshAccumulatorSeconds_ = 0.0;
    setFlightComputerMessage(
        QStringLiteral("TRANSFER BURN RUNNING. MANUAL STEERING LOCKED UNTIL IT ENDS."));
    refreshVisualization();
    Q_EMIT navigationChanged();
    Q_EMIT flightStatusChanged();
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
    Q_EMIT navigationChanged();
    Q_EMIT flightStatusChanged();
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
    addLostSalvageToField();
    emergencyTracker_.reset();
    frameWarningLevel_ = 0;
    slotWarningLevels_.fill(0);
    pduWarningLevel_ = 0;
    collisionLatch_.clear();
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

    Q_EMIT visualizationChanged();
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
        const bool isLostSatelliteDebris = lostDebrisOwners_.count(event.debrisId) != 0;
        const QString prefix = isLostSatelliteDebris
            ? (event.includesComponent ? QStringLiteral("LOST SATELLITE PART")
                                       : QStringLiteral("LOST SATELLITE MATERIAL"))
            : QStringLiteral("SALVAGE");
        const QString componentSuffix = event.includesComponent
            ? QStringLiteral(" / COMPONENT")
            : QString();

        switch (event.type) {
        case core::SalvageEvent::Type::SmallRecovered:
            message = QStringLiteral(
                "%1 RECOVERED: %2 / +%3 KG%4. CARGO UNSECURED UNTIL DOCKING.")
                .arg(prefix).arg(name).arg(mass).arg(componentSuffix);
            break;
        case core::SalvageEvent::Type::LargeChunkRecovered:
            message = QStringLiteral(
                "%1: %2 / PASS %3 OF %4 / +%5 KG%6. LEAVE ENVELOPE AND PASS AGAIN.")
                .arg(isLostSatelliteDebris ? QStringLiteral("LOST SATELLITE DEBRIS")
                                           : QStringLiteral("LARGE DEBRIS"))
                .arg(name)
                .arg(event.passesCompleted)
                .arg(event.passesRequired)
                .arg(mass)
                .arg(componentSuffix);
            break;
        case core::SalvageEvent::Type::LargeCompleted:
            message = QStringLiteral(
                "%1 RECOVERED: %2 / +%3 KG%4. CARGO UNSECURED UNTIL DOCKING.")
                .arg(isLostSatelliteDebris ? QStringLiteral("LOST SATELLITE DEBRIS")
                                           : QStringLiteral("LARGE DEBRIS"))
                .arg(name).arg(mass).arg(componentSuffix);
            break;
        case core::SalvageEvent::Type::CargoFull:
            message = QStringLiteral(
                "CARGO LIMIT REACHED. CANNOT RECOVER %1%2 YET (%3 KG CHUNK).")
                .arg(isLostSatelliteDebris ? QStringLiteral("LOST SATELLITE / ")
                                           : QString())
                .arg(name).arg(mass);
            break;
        }
    }
    if (!message.isEmpty()) {
        setFlightComputerMessage(message);
    }
    processRecoveredLostDebris(events);
}

void SimulationController::processRecoveredLostDebris(
    const std::vector<core::SalvageEvent> &events)
{
    std::set<std::string> maybeComplete;
    for (const core::SalvageEvent &event : events) {
        if (event.type != core::SalvageEvent::Type::SmallRecovered
            && event.type != core::SalvageEvent::Type::LargeCompleted) {
            continue;
        }
        const auto owner = lostDebrisOwners_.find(event.debrisId);
        if (owner == lostDebrisOwners_.end()) {
            continue;
        }
        maybeComplete.insert(owner->second.first);
        lostDebrisOwners_.erase(owner);
    }

    bool removedRecord = false;
    for (const std::string &ownerId : maybeComplete) {
        const bool stillHasDebris = std::any_of(
            lostDebrisOwners_.begin(), lostDebrisOwners_.end(),
            [&ownerId](const auto &entry) { return entry.second.first == ownerId; });
        if (stillHasDebris) {
            continue;
        }
        const auto &records = campaign_.lostSatellites();
        const auto record = std::find_if(
            records.begin(), records.end(), [&ownerId](const auto &item) {
                return item.originalId == ownerId;
            });
        if (record != records.end()) {
            (void)campaign_.removeLostSatellite(static_cast<std::size_t>(
                std::distance(records.begin(), record)));
            removedRecord = true;
        }
    }
    if (removedRecord) {
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        Q_EMIT campaignChanged();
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
    QString launchMessage = QStringLiteral(
        "ORBIT NOMINAL. A/D OR H/L BURNS. [ ] SELECTS A PROTOTYPE ARC. R EMERGENCY REPAIR. FLY THROUGH DEBRIS TO SALVAGE; LARGE WRECKS NEED MULTIPLE PASSES. RETURN TO THE BASE STATION TO DOCK.");
    if (!campaign_.lostSatellites().empty()) {
        launchMessage += QStringLiteral(
            " LOST SATELLITE DEBRIS TRACKED: %1 RECORD(S). RECOVERY REQUIRES ORDINARY SALVAGE PASSES.")
            .arg(static_cast<int>(campaign_.lostSatellites().size()));
    }
    setFlightComputerMessage(launchMessage);
    refreshVisualization();
    updateSalvagePresentation();
    Q_EMIT stateChanged();
    Q_EMIT telemetryChanged();
    Q_EMIT navigationChanged();
    Q_EMIT flightStatusChanged();
    Q_EMIT salvageChanged();
    updateConditionWarnings();
    evaluateFlightFailure();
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
    Q_EMIT stateChanged();
    Q_EMIT flightStatusChanged();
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
    Q_EMIT stateChanged();
    Q_EMIT flightStatusChanged();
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
    Q_EMIT stateChanged();
    Q_EMIT telemetryChanged();
    Q_EMIT navigationChanged();
    Q_EMIT flightStatusChanged();
    Q_EMIT salvageChanged();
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
        const double simulatedDeltaSeconds =
            static_cast<double>(stepsThisTick) * runtime_.fixedStepSeconds();
        advanceCampaignSimulation(simulatedDeltaSeconds);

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
                Q_EMIT salvageChanged();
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
            Q_EMIT salvageChanged();
        }
    }

    handleCollisionCheck();
    if (state_ != State::Running) {
        return;
    }
    if (core::isInsideStationRadius(
            runtime_.state().positionKm,
            core::prototypeStationPositionKm(runtime_.simulatedSeconds()))) {
        dockAtStation();
        return;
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
        Q_EMIT stateChanged();
        Q_EMIT telemetryChanged();
        Q_EMIT navigationChanged();
        Q_EMIT flightStatusChanged();
        Q_EMIT salvageChanged();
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
        Q_EMIT navigationChanged();
    }
    if (telemetryDirty) {
        Q_EMIT telemetryChanged();
    }
    if (flightStatusDirty) {
        Q_EMIT flightStatusChanged();
    }
}

// --- Milestone C: launch, docking, save, station menu ----------------------

QString SimulationController::stationScreen() const
{
    switch (stationScreen_) {
    case StationScreen::Hangar: return QStringLiteral("hangar");
    case StationScreen::Storage: return QStringLiteral("storage");
    case StationScreen::Shop: return QStringLiteral("shop");
    case StationScreen::Repair: return QStringLiteral("repair");
    case StationScreen::Launch: return QStringLiteral("launch");
    case StationScreen::Achievements: return QStringLiteral("achievements");
    case StationScreen::EasterEggs: return QStringLiteral("easterEggs");
    case StationScreen::Settings: return QStringLiteral("settings");
    case StationScreen::ConfirmNewRun: return QStringLiteral("confirmNewRun");
    case StationScreen::Root:
    default: return QStringLiteral("root");
    }
}

QString SimulationController::stationHeader() const
{
    return stationHeader_;
}

QVariantList SimulationController::stationMenuItems() const
{
    return stationMenuItems_;
}

int SimulationController::stationMenuIndex() const noexcept
{
    return stationMenuIndex_;
}

double SimulationController::basePowerFraction() const noexcept
{
    return campaign_.basePower().fraction();
}

bool SimulationController::basePowerWarning() const noexcept
{
    return campaign_.basePower().isWarning() || campaign_.basePower().isDepleted();
}

QString SimulationController::basePowerText() const
{
    return basePowerText_;
}

double SimulationController::frameConditionPercent() const noexcept
{
    const core::HangarSatellite *active = campaign_.activeSatellite();
    return active != nullptr ? active->frameCondition * 100.0 : 0.0;
}

QVariantList SimulationController::componentConditionEntries() const
{
    QVariantList entries;
    const core::HangarSatellite *active = campaign_.activeSatellite();
    if (active == nullptr) {
        return entries;
    }

    const auto append = [&entries](const QString &slotLabel,
                                   const QString &partName,
                                   double condition) {
        QVariantMap entry;
        entry.insert(QStringLiteral("slotLabel"), slotLabel);
        entry.insert(QStringLiteral("partName"), partName);
        entry.insert(QStringLiteral("conditionPercent"), condition * 100.0);
        entry.insert(QStringLiteral("warningLevel"),
                     core::conditionWarningLevel(condition));
        entry.insert(QStringLiteral("status"), QString::fromStdString(
            std::string(core::conditionStatusLabel(condition))));
        entry.insert(QStringLiteral("destroyed"), condition == 0.0);
        entries.append(entry);
    };

    append(QString(), QStringLiteral("FRAME"), active->frameCondition);
    std::map<QString, int> occurrences;
    for (std::size_t index = 0; index < active->slots.size(); ++index) {
        const auto &slot = active->slots[index];
        if (!slot.has_value()) {
            continue;
        }
        const QString baseName = componentFamilyLabel(slot->family);
        const int occurrence = ++occurrences[baseName];
        append(QStringLiteral("SLOT %1").arg(static_cast<int>(index) + 1),
               QStringLiteral("%1 %2").arg(baseName).arg(occurrence),
               slot->condition);
    }
    if (active->pdu.has_value()) {
        append(QString(), QStringLiteral("PDU"), active->pdu->condition);
    }
    return entries;
}

QVariantList SimulationController::lostSatelliteEntries() const
{
    QVariantList entries;
    for (const core::LostSatelliteSummary &summary : campaign_.lostSatelliteSummaries()) {
        QVariantMap entry;
        entry.insert(QStringLiteral("originalId"), QString::fromStdString(summary.originalId));
        entry.insert(QStringLiteral("name"), QString::fromStdString(summary.name));
        entry.insert(QStringLiteral("frameVariant"), QString::fromStdString(
            std::string(core::frameVariantName(summary.frameVariant))));
        entry.insert(QStringLiteral("timeSinceLossSeconds"), summary.timeSinceLossSeconds);
        entry.insert(QStringLiteral("lastKnownXKm"), summary.lastKnownPositionKm.x);
        entry.insert(QStringLiteral("lastKnownYKm"), summary.lastKnownPositionKm.y);
        entry.insert(QStringLiteral("lastKnownRadiusKm"), summary.lastKnownRadiusKm);
        entry.insert(QStringLiteral("recoverablePieceCount"),
                     static_cast<qulonglong>(summary.recoverablePieceCount));
        entries.append(entry);
    }
    return entries;
}

QString SimulationController::frameConditionText() const
{
    const core::HangarSatellite *active = campaign_.activeSatellite();
    if (active == nullptr) {
        return QStringLiteral("NO SATELLITE");
    }
    return QStringLiteral("FRAME %1% (%2)")
        .arg(active->frameCondition * 100.0, 0, 'f', 1)
        .arg(QString::fromStdString(
            std::string(core::frameVariantName(active->frameVariant))));
}

void SimulationController::advanceCampaignSimulation(double simulatedSeconds)
{
    campaign_.advanceTime(simulatedSeconds);
    (void)campaign_.basePower().advanceSimSeconds(simulatedSeconds);
    updateBasePowerPresentation();
}

void SimulationController::updateBasePowerPresentation()
{
    const core::BasePowerState &power = campaign_.basePower();
    const double percent = power.fraction() * 100.0;
    QString text = QStringLiteral("BASE POWER %1% (PROVISIONAL DRAIN)")
        .arg(percent, 0, 'f', 0);
    if (power.isDepleted()) {
        text = QStringLiteral("BASE POWER 0% (PROVISIONAL; NO FAILURE)");
    } else if (power.isWarning()) {
        text = QStringLiteral("BASE POWER LOW: %1% (PROVISIONAL WARNING)")
            .arg(percent, 0, 'f', 0);
    }
    if (text != basePowerText_) {
        basePowerText_ = text;
        Q_EMIT basePowerChanged();
    }
    if (power.isWarning() && !basePowerWarningAnnounced_) {
        basePowerWarningAnnounced_ = true;
        setFlightComputerMessage(
            QStringLiteral("BASE POWER LOW: %1% (PROVISIONAL DRAIN; NO FAILURE).")
                .arg(percent, 0, 'f', 0));
    } else if (!power.isWarning() && !power.isDepleted()) {
        basePowerWarningAnnounced_ = false;
    }
}

bool SimulationController::writeSaveFile()
{
    const QString directory = saveDirectory();
    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        return false;
    }
    const QString savePath = saveFilePath();
    const QString backupPath = backupFilePath();
    // Rotate the previous save into the single backup snapshot first, using an
    // atomic replacement so a crash cannot leave a half-written backup.
    QByteArray previous;
    if (readSaveFileBytes(savePath, &previous)
        && !writeFileAtomically(backupPath, previous)) {
        return false;
    }
    const std::string text = core::serializeCampaign(campaign_);
    const QByteArray data = QByteArray::fromStdString(text);
    return writeFileAtomically(savePath, data);
}

void SimulationController::saveGame()
{
    // The last valid station save is the campaign recovery point (DESIGN.md
    // section 9.4), so manual saving is refused while an expedition is active.
    if (state_ == State::Running || state_ == State::Paused) {
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        setFlightComputerMessage(
            QStringLiteral("SAVE REFUSED: DOCK AT THE STATION TO SAVE. THE LAST STATION SAVE IS KEPT."));
        return;
    }
    const bool saved = writeSaveFile();
    refreshStationMenu();
    Q_EMIT stationMenuChanged();
    setFlightComputerMessage(saved
        ? QStringLiteral("CAMPAIGN SAVED. THE PREVIOUS SAVE IS KEPT AS ONE BACKUP SNAPSHOT.")
        : QStringLiteral("SAVE FAILED: STORAGE IS NOT AVAILABLE."));
}

void SimulationController::loadSavedCampaign()
{
    bool loaded = false;
    bool loadedFromBackup = false;
    QByteArray data;
    core::BaseCampaign parsed;
    if (readSaveFileBytes(saveFilePath(), &data)
        && core::deserializeCampaign(
            std::string(data.constData(), static_cast<std::size_t>(data.size())),
            parsed)) {
        campaign_ = std::move(parsed);
        loaded = true;
    } else {
        // The primary save is missing, oversized, or damaged. Try the single
        // backup snapshot before falling back to a new campaign.
        parsed = core::BaseCampaign{};
        if (readSaveFileBytes(backupFilePath(), &data)
            && core::deserializeCampaign(
                std::string(data.constData(), static_cast<std::size_t>(data.size())),
                parsed)) {
            campaign_ = std::move(parsed);
            loaded = true;
            loadedFromBackup = true;
        }
    }
    refreshStationMenu();
    updateBasePowerPresentation();
    QString message;
    if (loadedFromBackup) {
        message = QStringLiteral("SAVE FILE IS DAMAGED OR MISSING. CAMPAIGN LOADED FROM BACKUP. PRESS SPACE TO LAUNCH, OR PRESS M FOR THE STATION MENU.");
    } else if (loaded) {
        message = QStringLiteral("CAMPAIGN LOADED. PRESS SPACE TO LAUNCH, OR PRESS M FOR THE STATION MENU.");
    } else {
        message = QStringLiteral("NO VALID SAVE FOUND. NEW CAMPAIGN STARTED. PRESS SPACE TO LAUNCH, OR PRESS M FOR THE STATION MENU.");
    }
    setFlightComputerMessage(message);
    Q_EMIT stationMenuChanged();
    Q_EMIT campaignChanged();
}

void SimulationController::prepareForQuit()
{
    if (state_ == State::Running || state_ == State::Paused) {
        // D-132: quitting during an active flight loses the active satellite.
        // Mark it as lost debris and save that before the application exits.
        loseActiveSatellite();
    }
}

void SimulationController::quitApplication()
{
    prepareForQuit();
    QCoreApplication::quit();
}

void SimulationController::launchExpedition()
{
    if (state_ == State::Running || state_ == State::Paused) {
        return;
    }
    core::HangarSatellite *active = campaign_.activeSatellite();
    if (active == nullptr) {
        setFlightComputerMessage(
            QStringLiteral("LAUNCH REFUSED: NO SATELLITE IN THE HANGAR. BUILD A FRAME IN THE CONSTRUCTION SHOP."));
        return;
    }
    if (!active->isLaunchReady()) {
        setFlightComputerMessage(
            QStringLiteral("LAUNCH REFUSED: ALL EIGHT SLOTS AND THE PDU MUST BE FITTED. OPEN THE CONSTRUCTION SHOP."));
        return;
    }
    if (!campaign_.consumePreparationKit(*active)) {
        setFlightComputerMessage(
            QStringLiteral("LAUNCH REFUSED: NOT ENOUGH STORED GOODS FOR THE PREPARATION KIT."));
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        return;
    }
    stationScreen_ = StationScreen::Root;
    stationMenuIndex_ = 0;
    deploySatellite();
    refreshStationMenu();
    Q_EMIT stationMenuChanged();
    Q_EMIT campaignChanged();
}

void SimulationController::openStationMenu()
{
    if (state_ == State::Running || state_ == State::Paused) {
        return;
    }
    state_ = State::Docked;
    stationScreen_ = StationScreen::Root;
    stationMenuIndex_ = 0;
    refreshStationMenu();
    updateBasePowerPresentation();
    setFlightComputerMessage(
        QStringLiteral("STATION MENU. UP/DOWN OR W/S SELECT. ENTER ACTIVATES. ESC OR BACKSPACE GOES BACK. M CLOSES AT THE MAIN MENU."));
    Q_EMIT stateChanged();
    Q_EMIT stationMenuChanged();
    Q_EMIT flightStatusChanged();
}

void SimulationController::toggleStationMenu()
{
    if (state_ == State::Docked) {
        menuBack();
    } else if (state_ == State::Stowed) {
        openStationMenu();
    }
}

// D-088 / D-123: Settings lives on the top bar, not in the main station menu.
// It is a placeholder screen for now and is available at the station only.
void SimulationController::openSettings()
{
    if (state_ == State::Running || state_ == State::Paused) {
        setFlightComputerMessage(
            QStringLiteral("SETTINGS ARE AVAILABLE AT THE STATION. DOCK OR STOW TO OPEN THEM."));
        return;
    }
    if (state_ == State::Stowed) {
        openStationMenu();
    }
    setStationScreen(StationScreen::Settings);
    setFlightComputerMessage(
        QStringLiteral("SETTINGS ARE NOT DESIGNED YET. THIS SCREEN IS A PLACEHOLDER."));
}

void SimulationController::menuUp()
{
    if (!isDocked() || currentMenu_.empty()) {
        return;
    }
    const int count = static_cast<int>(currentMenu_.size());
    stationMenuIndex_ = (stationMenuIndex_ + count - 1) % count;
    Q_EMIT stationMenuChanged();
}

void SimulationController::menuDown()
{
    if (!isDocked() || currentMenu_.empty()) {
        return;
    }
    const int count = static_cast<int>(currentMenu_.size());
    stationMenuIndex_ = (stationMenuIndex_ + 1) % count;
    Q_EMIT stationMenuChanged();
}

void SimulationController::menuBack()
{
    if (!isDocked()) {
        return;
    }
    if (stationScreen_ == StationScreen::Repair) {
        setStationScreen(StationScreen::Shop);
        return;
    }
    if (stationScreen_ == StationScreen::Root) {
        state_ = State::Stowed;
        stationMenuIndex_ = 0;
        refreshStationMenu();
        setFlightComputerMessage(
            QStringLiteral("STATION MENU CLOSED. PRESS SPACE TO LAUNCH OR M FOR THE MENU."));
        Q_EMIT stateChanged();
        Q_EMIT stationMenuChanged();
        Q_EMIT flightStatusChanged();
        return;
    }
    setStationScreen(StationScreen::Root);
}

void SimulationController::setStationScreen(StationScreen screen)
{
    stationScreen_ = screen;
    stationMenuIndex_ = 0;
    refreshStationMenu();
    Q_EMIT stationMenuChanged();
    Q_EMIT campaignChanged();
}

void SimulationController::menuActivate()
{
    if (!isDocked() || currentMenu_.empty() || stationMenuIndex_ < 0
        || stationMenuIndex_ >= static_cast<int>(currentMenu_.size())) {
        return;
    }
    const QString id = currentMenu_[static_cast<std::size_t>(stationMenuIndex_)].id;
    if (id.isEmpty()) {
        return;
    }
    std::string error;

    if (id == QStringLiteral("hangar")) {
        setStationScreen(StationScreen::Hangar);
    } else if (id == QStringLiteral("storage")) {
        setStationScreen(StationScreen::Storage);
    } else if (id == QStringLiteral("settings")) {
        setStationScreen(StationScreen::Settings);
        setFlightComputerMessage(
            QStringLiteral("SETTINGS ARE NOT DESIGNED YET. THIS SCREEN IS A PLACEHOLDER."));
    } else if (id.startsWith(QStringLiteral("install:"))) {
        const QStringList pieces = id.split(QLatin1Char(':'));
        bool slotOk = false;
        bool partOk = false;
        const int slot = pieces.size() == 3 ? pieces[1].toInt(&slotOk) : -1;
        const int part = pieces.size() == 3 ? pieces[2].toInt(&partOk) : -1;
        if (slotOk && partOk && slot >= 0 && part >= 0
            && !campaign_.hangar().empty()
            && campaign_.installComponentFromStorage(
                campaign_.activeSatelliteIndex(),
                static_cast<std::size_t>(slot),
                static_cast<std::size_t>(part), &error)) {
            setFlightComputerMessage(
                QStringLiteral("PART INSTALLED INTO SLOT %1.").arg(slot + 1));
        } else {
            if (error.empty()) {
                error = "Could not install the part.";
            }
            setFlightComputerMessage(
                QStringLiteral("INSTALL FAILED: %1")
                    .arg(QString::fromStdString(error).toUpper()));
        }
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        Q_EMIT campaignChanged();
    } else if (id.startsWith(QStringLiteral("removeSlot:"))) {
        bool converted = false;
        const int slot = id.mid(11).toInt(&converted);
        if (converted && slot >= 0 && !campaign_.hangar().empty()
            && campaign_.removeComponentToStorage(
                campaign_.activeSatelliteIndex(),
                static_cast<std::size_t>(slot), &error)) {
            setFlightComputerMessage(
                QStringLiteral("PART REMOVED FROM SLOT %1 TO BASE STORAGE.").arg(slot + 1));
        } else {
            if (error.empty()) {
                error = "Could not remove the part.";
            }
            setFlightComputerMessage(
                QStringLiteral("REMOVE FAILED: %1")
                    .arg(QString::fromStdString(error).toUpper()));
        }
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        Q_EMIT campaignChanged();
    } else if (id == QStringLiteral("shop")) {
        setStationScreen(StationScreen::Shop);
    } else if (id == QStringLiteral("launch")) {
        setStationScreen(StationScreen::Launch);
    } else if (id == QStringLiteral("achievements")) {
        setStationScreen(StationScreen::Achievements);
        setFlightComputerMessage(
            QStringLiteral("ACHIEVEMENTS ARE NOT DESIGNED YET. THIS SCREEN IS A PLACEHOLDER."));
    } else if (id == QStringLiteral("easterEggs")) {
        setStationScreen(StationScreen::EasterEggs);
        setFlightComputerMessage(
            QStringLiteral("EASTER EGGS ARE NOT IMPLEMENTED YET. THIS SCREEN IS A PLACEHOLDER."));
    } else if (id == QStringLiteral("save")) {
        saveGame();
    } else if (id == QStringLiteral("newRun")) {
        setStationScreen(StationScreen::ConfirmNewRun);
    } else if (id == QStringLiteral("confirmNewRun")) {
        newRun();
    } else if (id == QStringLiteral("quit")) {
        quitApplication();
    } else if (id == QStringLiteral("back")) {
        menuBack();
    } else if (id.startsWith(QStringLiteral("select:"))) {
        bool converted = false;
        const int index = id.mid(7).toInt(&converted);
        if (converted && index >= 0
            && campaign_.setActiveSatellite(static_cast<std::size_t>(index))) {
            const core::HangarSatellite *active = campaign_.activeSatellite();
            setFlightComputerMessage(
                QStringLiteral("ACTIVE SATELLITE: %1")
                    .arg(QString::fromStdString(active != nullptr ? active->name : std::string())));
        }
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        Q_EMIT campaignChanged();
    } else if (id == QStringLiteral("build:standard")
               || id == QStringLiteral("build:scrap")) {
        const core::FrameVariant variant = id == QStringLiteral("build:scrap")
            ? core::FrameVariant::ScrapMix
            : core::FrameVariant::StandardMetal;
        const auto built = campaign_.buildSatellite(variant, std::string(), &error);
        if (built.has_value()) {
            setFlightComputerMessage(
                QStringLiteral("FRAME BUILT: %1. FILL ALL EIGHT SLOTS IN THE HANGAR/SHOP, THEN LAUNCH.")
                    .arg(QString::fromStdString(campaign_.hangar()[*built].name)));
        } else {
            setFlightComputerMessage(
                QStringLiteral("BUILD FAILED: %1")
                    .arg(QString::fromStdString(error).toUpper()));
        }
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        Q_EMIT campaignChanged();
    } else if (id == QStringLiteral("dismantle")) {
        if (campaign_.hangar().empty()) {
            setFlightComputerMessage(QStringLiteral("DISMANTLE FAILED: NO SATELLITE."));
        } else if (campaign_.dismantleSatellite(
                       campaign_.activeSatelliteIndex(), &error)) {
            setFlightComputerMessage(
                QStringLiteral("SATELLITE DISMANTLED. PARTS AND FRAME MATERIALS RETURNED TO STORAGE."));
        } else {
            setFlightComputerMessage(
                QStringLiteral("DISMANTLE FAILED: %1")
                    .arg(QString::fromStdString(error).toUpper()));
        }
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        Q_EMIT campaignChanged();
    } else if (id == QStringLiteral("buildPdu")) {
        if (campaign_.buildSparePdu(&error)) {
            setFlightComputerMessage(
                QStringLiteral("SPARE PDU BUILT AND STORED. USE INSTALL REPLACEMENT PDU ON A SATELLITE MISSING ITS PDU."));
        } else {
            setFlightComputerMessage(
                QStringLiteral("PDU BUILD FAILED: %1")
                    .arg(QString::fromStdString(error).toUpper()));
        }
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        Q_EMIT campaignChanged();
    } else if (id == QStringLiteral("installPdu")) {
        if (!campaign_.hangar().empty()
            && campaign_.installReplacementPdu(
                campaign_.activeSatelliteIndex(), &error)) {
            setFlightComputerMessage(
                QStringLiteral("REPLACEMENT PDU INSTALLED AT FULL CONDITION."));
        } else {
            setFlightComputerMessage(
                QStringLiteral("PDU INSTALL FAILED: %1")
                    .arg(QString::fromStdString(error.empty() ? std::string("NO SATELLITE") : error).toUpper()));
        }
        refreshStationMenu();
        Q_EMIT stationMenuChanged();
        Q_EMIT campaignChanged();
    } else if (id.startsWith(QStringLiteral("repairTarget:"))) {
        setRepairTarget(id.mid(13));
    } else if (id.startsWith(QStringLiteral("doRepair:"))) {
        applyRepair(id == QStringLiteral("doRepair:large")
                ? core::RepairSize::Large
                : core::RepairSize::Small);
    } else if (id == QStringLiteral("launchNow")) {
        launchExpedition();
    }
}

QString SimulationController::satelliteSummary(
    const core::HangarSatellite &satellite) const
{
    const QString pduText = satellite.pdu.has_value()
        ? QStringLiteral("%1%").arg(satellite.pdu->condition * 100.0, 0, 'f', 0)
        : QStringLiteral("MISSING");
    QString text = QStringLiteral("FRAME %1 %2% / SLOTS %3/8 / PDU %4 / %5")
        .arg(QString::fromStdString(std::string(core::frameVariantName(satellite.frameVariant))))
        .arg(satellite.frameCondition * 100.0, 0, 'f', 0)
        .arg(static_cast<int>(satellite.filledSlotCount()))
        .arg(pduText)
        .arg(satellite.isLaunchReady()
                ? QStringLiteral("READY TO LAUNCH")
                : QStringLiteral("NOT READY"));
    return text;
}

QString SimulationController::kitSummary(
    const core::HangarSatellite &satellite) const
{
    QStringList parts;
    for (const core::MaterialCost &cost : core::preparationKit(satellite.filledSlotCount())) {
        parts << QStringLiteral("%1 KG %2 (HAVE %3 KG)")
            .arg(cost.massKg, 0, 'f', 1)
            .arg(materialLabel(cost.material).toUpper())
            .arg(campaign_.storage().materialMassKg(cost.material), 0, 'f', 1);
    }
    return parts.join(QStringLiteral(" + "));
}

void SimulationController::setRepairTarget(const QString &target)
{
    repairTarget_ = target;
    setStationScreen(StationScreen::Repair);
}

void SimulationController::applyRepair(core::RepairSize size)
{
    std::string error;
    bool repaired = false;
    const core::HangarSatellite *active = campaign_.activeSatellite();
    const std::size_t activeIndex = campaign_.activeSatelliteIndex();
    if (active == nullptr) {
        error = "No active satellite.";
    } else if (repairTarget_ == QStringLiteral("frame")) {
        repaired = campaign_.repairFrame(activeIndex, size, &error);
    } else if (repairTarget_ == QStringLiteral("pdu")) {
        repaired = campaign_.repairPdu(activeIndex, size, &error);
    } else if (repairTarget_.startsWith(QStringLiteral("slot:"))) {
        bool converted = false;
        const int slot = repairTarget_.mid(5).toInt(&converted);
        if (converted && slot >= 0) {
            repaired = campaign_.repairSlotComponent(
                activeIndex, static_cast<std::size_t>(slot), size, &error);
        } else {
            error = "No such repair target.";
        }
    } else {
        error = "No repair target selected.";
    }
    refreshStationMenu();
    Q_EMIT stationMenuChanged();
    Q_EMIT campaignChanged();
    setFlightComputerMessage(repaired
        ? QStringLiteral("REPAIR COMPLETE. CONDITION RESTORED; QUALITY UNCHANGED.")
        : QStringLiteral("REPAIR FAILED: %1")
              .arg(QString::fromStdString(error).toUpper()));
}

void SimulationController::refreshStationMenu()
{
    currentMenu_.clear();
    const core::HangarSatellite *active = campaign_.activeSatellite();
    const auto add = [this](
                         const QString &id,
                         const QString &label,
                         const QString &detail) {
        currentMenu_.push_back(MenuItem{id, label, detail});
    };
    const QString backId = QStringLiteral("back");

    switch (stationScreen_) {
    case StationScreen::Root: {
        stationHeader_ = QStringLiteral("STATION MENU  /  BASE POWER %1%")
            .arg(campaign_.basePower().fraction() * 100.0, 0, 'f', 0);
        // Confirmed main station menu order (D-123): Hangar, Construction
        // shop, Achievements, Easter eggs, Launch. The remaining confirmed
        // station options follow; Settings lives on the top bar (D-088).
        const QString lostSummary = campaign_.lostSatellites().empty()
            ? QStringLiteral("NO LOST SATELLITE RECORDS")
            : QStringLiteral("%1 LOST RECORD(S) / SEE HANGAR FOR ORBIT AND RECOVERY")
                  .arg(static_cast<int>(campaign_.lostSatellites().size()));
        add(QStringLiteral("hangar"), QStringLiteral("HANGAR"),
            QStringLiteral("%1 SATELLITE(S) / ACTIVE: %2 / %3")
                .arg(static_cast<int>(campaign_.hangar().size()))
                .arg(active != nullptr
                        ? QString::fromStdString(active->name)
                        : QStringLiteral("NONE"))
                .arg(lostSummary));
        add(QStringLiteral("shop"), QStringLiteral("CONSTRUCTION SHOP"),
            QStringLiteral("BUILD / FIT AND REMOVE PARTS / SPARE PDU / REPAIR / DISMANTLE"));
        add(QStringLiteral("achievements"), QStringLiteral("ACHIEVEMENTS"),
            QStringLiteral("PLACEHOLDER"));
        add(QStringLiteral("easterEggs"), QStringLiteral("EASTER EGGS"),
            QStringLiteral("PLACEHOLDER"));
        add(QStringLiteral("launch"), QStringLiteral("LAUNCH EXPEDITION"),
            active != nullptr ? kitSummary(*active) : QStringLiteral("NO SATELLITE"));
        add(QStringLiteral("storage"), QStringLiteral("BASE STORAGE / CARGO TRANSFER"),
            QStringLiteral("%1 KG MATERIALS / %2 STORED PARTS")
                .arg(campaign_.storage().totalMaterialMassKg(), 0, 'f', 1)
                .arg(static_cast<int>(
                    campaign_.storage().components().components().size())));
        add(QStringLiteral("save"), QStringLiteral("SAVE CAMPAIGN"),
            QStringLiteral("KEEPS THE PREVIOUS SAVE AS ONE BACKUP"));
        add(QStringLiteral("newRun"), QStringLiteral("NEW RUN (FACTORY RESET)"),
            QStringLiteral("ERASES ALL PROGRESS AND ALL SATELLITES"));
        add(QStringLiteral("quit"), QStringLiteral("QUIT"),
            QStringLiteral("CLOSE THE APPLICATION"));
        break;
    }
    case StationScreen::Hangar: {
        stationHeader_ = QStringLiteral("HANGAR");
        for (std::size_t index = 0; index < campaign_.hangar().size(); ++index) {
            const core::HangarSatellite &satellite = campaign_.hangar()[index];
            const bool isActive = index == campaign_.activeSatelliteIndex();
            add(QStringLiteral("select:%1").arg(static_cast<int>(index)),
                QString::fromStdString(satellite.name)
                    + (isActive ? QStringLiteral("  [ACTIVE]") : QString()),
                satelliteSummary(satellite));
        }
        for (const core::LostSatelliteSummary &lost : campaign_.lostSatelliteSummaries()) {
            const QString orbit = QStringLiteral("LAST ORBIT %1 KM / X %2 KM / Y %3 KM")
                .arg(lost.lastKnownRadiusKm, 0, 'f', 1)
                .arg(lost.lastKnownPositionKm.x, 0, 'f', 1)
                .arg(lost.lastKnownPositionKm.y, 0, 'f', 1);
            add(QString(), QStringLiteral("LOST SATELLITE: %1")
                    .arg(QString::fromStdString(lost.name).toUpper()),
                QStringLiteral("FRAME %1 / AGE %2 SIM S / %3 RECOVERABLE PARTS / %4 / RECOVER BY ORDINARY SALVAGE PASSES ON A LATER FLIGHT")
                    .arg(QString::fromStdString(std::string(
                        core::frameVariantName(lost.frameVariant))).toUpper())
                    .arg(lost.timeSinceLossSeconds, 0, 'f', 0)
                    .arg(static_cast<qulonglong>(lost.recoverablePieceCount))
                    .arg(orbit));
        }
        add(backId, QStringLiteral("BACK"), QStringLiteral("RETURN TO STATION MENU"));
        break;
    }
    case StationScreen::Storage: {
        stationHeader_ = QStringLiteral("BASE STORAGE  /  CARGO TRANSFER (UNLIMITED)");
        const core::BaseStorage &storage = campaign_.storage();
        for (const core::CargoMaterialEntry &entry : storage.materials()) {
            if (entry.massKg <= 0.0) {
                continue;
            }
            add(QString(), materialLabel(entry.material).toUpper(),
                QStringLiteral("%1 KG STORED").arg(entry.massKg, 0, 'f', 2));
        }
        const auto &storedParts = storage.components().components();
        for (const core::ComponentState &part : storedParts) {
            add(QString(),
                QStringLiteral("STORED PART: %1").arg(componentDisplayName(part).toUpper()),
                QStringLiteral("CONDITION %1% / MASS %2 KG / FIT IT IN THE CONSTRUCTION SHOP")
                    .arg(part.condition * 100.0, 0, 'f', 0)
                    .arg(part.massKg, 0, 'f', 2));
        }
        if (storage.materials().empty() && storedParts.empty()) {
            add(QString(), QStringLiteral("BASE STORAGE IS EMPTY"),
                QStringLiteral("DOCK WITH CARGO TO UNLOAD IT AUTOMATICALLY"));
        }
        add(backId, QStringLiteral("BACK"), QStringLiteral("RETURN TO STATION MENU"));
        break;
    }
    case StationScreen::Shop: {
        stationHeader_ = QStringLiteral("CONSTRUCTION SHOP");
        add(QStringLiteral("build:standard"),
            QStringLiteral("BUILD SATELLITE: STANDARD METAL FRAME"),
            materialCostList(
                core::starterFrameRecipe(core::FrameVariant::StandardMetal),
                campaign_.storage()));
        add(QStringLiteral("build:scrap"),
            QStringLiteral("BUILD SATELLITE: SCRAP MIX FRAME"),
            materialCostList(
                core::starterFrameRecipe(core::FrameVariant::ScrapMix),
                campaign_.storage()));
        add(QStringLiteral("dismantle"), QStringLiteral("DISMANTLE ACTIVE SATELLITE"),
            QStringLiteral("RETURNS PARTS + %1% FRAME MATERIALS")
                .arg(core::provisional::DismantleFrameMaterialRecoveryShare
                         * 100.0, 0, 'f', 0));
        add(QStringLiteral("buildPdu"), QStringLiteral("BUILD SPARE PDU"),
            materialCostList(core::sparePduRecipe(), campaign_.storage()));
        if (active != nullptr && !active->pdu.has_value()) {
            add(QStringLiteral("installPdu"), QStringLiteral("INSTALL REPLACEMENT PDU"),
                QStringLiteral("USES A SPARE PDU FROM STORAGE"));
        }
        if (active != nullptr) {
            const auto &storedParts = campaign_.storage().components().components();
            for (std::size_t slot = 0; slot < active->slots.size(); ++slot) {
                if (active->slots[slot].has_value()) {
                    const core::ComponentState &part = *active->slots[slot];
                    add(QStringLiteral("removeSlot:%1").arg(static_cast<int>(slot)),
                        QStringLiteral("REMOVE FROM SLOT %1: %2")
                            .arg(static_cast<int>(slot) + 1)
                            .arg(componentDisplayName(part).toUpper()),
                        QStringLiteral("CONDITION %1% / RETURNS TO BASE STORAGE")
                            .arg(part.condition * 100.0, 0, 'f', 0));
                } else {
                    const core::SlotType slotKind = core::starterFrameSlots()[slot];
                    const QString slotTypeText =
                        QString::fromStdString(std::string(core::slotTypeName(slotKind))).toUpper();
                    for (std::size_t index = 0; index < storedParts.size(); ++index) {
                        const core::ComponentState &part = storedParts[index];
                        if (!core::isSlotCompatible(part.family, slotKind)) {
                            continue;
                        }
                        add(QStringLiteral("install:%1:%2")
                                .arg(static_cast<int>(slot))
                                .arg(static_cast<int>(index)),
                            QStringLiteral("FIT SLOT %1 (%2): %3")
                                .arg(static_cast<int>(slot) + 1)
                                .arg(slotTypeText)
                                .arg(componentDisplayName(part).toUpper()),
                            QStringLiteral("CONDITION %1% / QUALITY %2 / FROM BASE STORAGE")
                                .arg(part.condition * 100.0, 0, 'f', 0)
                                .arg(part.quality, 0, 'f', 2));
                    }
                }
            }
        }
        if (active != nullptr) {
            add(QStringLiteral("repairTarget:frame"),
                QStringLiteral("REPAIR FRAME (%1)")
                    .arg(QString::fromStdString(std::string(
                        core::frameVariantName(active->frameVariant)))),
                QStringLiteral("CONDITION %1% / %2")
                    .arg(active->frameCondition * 100.0, 0, 'f', 0)
                    .arg(repairMaterialList(
                        core::repairMaterialsFor(core::ComponentFamily::Frame))));
            if (active->pdu.has_value()) {
                add(QStringLiteral("repairTarget:pdu"), QStringLiteral("REPAIR PDU"),
                    QStringLiteral("CONDITION %1% / %2")
                        .arg(active->pdu->condition * 100.0, 0, 'f', 0)
                        .arg(repairMaterialList(
                            core::repairMaterialsFor(core::ComponentFamily::Pdu))));
            }
            for (std::size_t index = 0; index < active->slots.size(); ++index) {
                if (!active->slots[index].has_value()) {
                    continue;
                }
                const core::ComponentState &part = *active->slots[index];
                add(QStringLiteral("repairTarget:slot:%1").arg(static_cast<int>(index)),
                    QStringLiteral("REPAIR %1").arg(componentDisplayName(part).toUpper()),
                    QStringLiteral("CONDITION %1%").arg(part.condition * 100.0, 0, 'f', 0)
                        + (part.condition < 0.5 ? QStringLiteral(" / DAMAGED") : QString()));
            }
        }
        add(backId, QStringLiteral("BACK"), QStringLiteral("RETURN TO STATION MENU"));
        break;
    }
    case StationScreen::Repair: {
        stationHeader_ = QStringLiteral("STATION REPAIR  /  INSTANT  /  SMALL OR LARGE");
        const auto repairPlan = [this](core::RepairSize size) {
            if (campaign_.activeSatellite() == nullptr) {
                return QStringLiteral("NO ACTIVE SATELLITE");
            }
            const std::size_t activeIndex = campaign_.activeSatelliteIndex();
            core::RepairQuote quote;
            if (repairTarget_ == QStringLiteral("frame")) {
                quote = campaign_.quoteFrameRepair(activeIndex, size);
            } else if (repairTarget_ == QStringLiteral("pdu")) {
                quote = campaign_.quotePduRepair(activeIndex, size);
                if (quote.status == core::RepairQuoteStatus::MissingTarget) {
                    return QStringLiteral("PDU MISSING: BUILD AND INSTALL A SPARE PDU");
                }
            } else if (repairTarget_.startsWith(QStringLiteral("slot:"))) {
                bool converted = false;
                const int slot = repairTarget_.mid(5).toInt(&converted);
                if (!converted || slot < 0) {
                    return QStringLiteral("SLOT EMPTY OR DESTROYED: REPLACE THE PART");
                }
                quote = campaign_.quoteSlotRepair(
                    activeIndex, static_cast<std::size_t>(slot), size);
                if (quote.status == core::RepairQuoteStatus::MissingTarget) {
                    return QStringLiteral("SLOT EMPTY OR DESTROYED: REPLACE THE PART");
                }
            } else {
                return QStringLiteral("NO REPAIR TARGET");
            }
            switch (quote.status) {
            case core::RepairQuoteStatus::Ready:
                return QStringLiteral("COSTS %1 KG %2 (HAVE %3 KG)")
                    .arg(quote.costKg, 0, 'f', 2)
                    .arg(repairMaterialList(quote.materials))
                    .arg(quote.haveKg, 0, 'f', 1);
            case core::RepairQuoteStatus::Destroyed:
                return QStringLiteral("DESTROYED: REPLACE THE PART");
            case core::RepairQuoteStatus::AtMaximum:
                return QStringLiteral("ALREADY AT MAXIMUM CONDITION");
            case core::RepairQuoteStatus::MissingTarget:
            case core::RepairQuoteStatus::NoSatellite:
            default:
                return QStringLiteral("NO ACTIVE SATELLITE");
            }
        };
        add(QStringLiteral("doRepair:small"),
            QStringLiteral("SMALL REPAIR: +%1 CONDITION").arg(repairSizeGainText(core::RepairSize::Small)),
            repairPlan(core::RepairSize::Small));
        add(QStringLiteral("doRepair:large"),
            QStringLiteral("LARGE REPAIR: +%1 CONDITION").arg(repairSizeGainText(core::RepairSize::Large)),
            repairPlan(core::RepairSize::Large));
        add(backId, QStringLiteral("BACK"), QStringLiteral("RETURN TO CONSTRUCTION SHOP"));
        break;
    }
    case StationScreen::Launch: {
        stationHeader_ = QStringLiteral("LAUNCH EXPEDITION");
        if (active != nullptr) {
            add(QStringLiteral("launchNow"), QStringLiteral("LAUNCH NOW"),
                QStringLiteral("%1 / KIT: %2")
                    .arg(active->isLaunchReady()
                            ? QStringLiteral("READY")
                            : QStringLiteral("NOT READY: FILL ALL EIGHT SLOTS AND FIT A PDU"),
                         kitSummary(*active)));
        } else {
            add(QString(), QStringLiteral("NO SATELLITE IN THE HANGAR"),
                QStringLiteral("BUILD A FRAME IN THE CONSTRUCTION SHOP"));
        }
        add(backId, QStringLiteral("BACK"), QStringLiteral("RETURN TO STATION MENU"));
        break;
    }
    case StationScreen::Achievements: {
        stationHeader_ = QStringLiteral("ACHIEVEMENTS  /  PLACEHOLDER");
        add(QString(), QStringLiteral("ACHIEVEMENTS ARE PLANNED"),
            QStringLiteral("NO ACHIEVEMENTS EXIST IN THE FIRST PLAYABLE SLICE"));
        add(backId, QStringLiteral("BACK"), QStringLiteral("RETURN TO STATION MENU"));
        break;
    }
    case StationScreen::EasterEggs: {
        stationHeader_ = QStringLiteral("EASTER EGGS  /  PLACEHOLDER");
        add(QString(), QStringLiteral("EASTER EGGS ARE PLANNED"),
            QStringLiteral("EASTER EGGS APPEAR HERE WHEN IMPLEMENTED"));
        add(backId, QStringLiteral("BACK"), QStringLiteral("RETURN TO STATION MENU"));
        break;
    }
    case StationScreen::Settings: {
        stationHeader_ = QStringLiteral("SETTINGS  /  PLACEHOLDER");
        add(QString(), QStringLiteral("SETTINGS ARE NOT DESIGNED YET"),
            QStringLiteral("THIS SCREEN IS A PLACEHOLDER"));
        add(backId, QStringLiteral("BACK"), QStringLiteral("RETURN TO STATION MENU"));
        break;
    }
    case StationScreen::ConfirmNewRun:
    default: {
        stationHeader_ = QStringLiteral("NEW RUN  /  FACTORY RESET");
        add(QStringLiteral("confirmNewRun"),
            QStringLiteral("CONFIRM NEW RUN: ERASES ALL PROGRESS"),
            QStringLiteral("THIS CANNOT BE UNDONE. ONE BASIC SATELLITE REMAINS."));
        add(backId, QStringLiteral("CANCEL"), QStringLiteral("RETURN TO STATION MENU"));
        break;
    }
    }

    stationMenuItems_.clear();
    for (const MenuItem &item : currentMenu_) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), item.id);
        map.insert(QStringLiteral("label"), item.label);
        map.insert(QStringLiteral("detail"), item.detail);
        stationMenuItems_.append(map);
    }
    const int count = static_cast<int>(currentMenu_.size());
    if (stationMenuIndex_ < 0) {
        stationMenuIndex_ = 0;
    }
    if (stationMenuIndex_ >= count) {
        stationMenuIndex_ = count > 0 ? count - 1 : 0;
    }
}

void SimulationController::addLostSalvageToField()
{
    lostDebrisOwners_.clear();
    const auto &lostRecords = campaign_.lostSatellites();
    for (std::size_t recordIndex = 0; recordIndex < lostRecords.size(); ++recordIndex) {
        // Each lost satellite gets its own debris-id block (32 ids) so two lost
        // satellites never share ids in the field.
        const std::uint64_t firstDebrisId =
            2100 + static_cast<std::uint64_t>(recordIndex) * 32;
        const auto objects = core::lostSatelliteSalvageObjects(
            lostRecords[recordIndex], campaign_.timeSeconds(), firstDebrisId);
        for (const core::LostSalvageObject &object : objects) {
            core::SalvageObjectDefinition definition;
            definition.name = object.name;
            definition.sizeClass = core::DebrisSizeClass::Small;
            definition.state = object.state;
            definition.passYields = object.passYields;
            if (salvageField_.add(object.debrisId, std::move(definition))) {
                lostDebrisOwners_.emplace(
                    object.debrisId,
                    std::make_pair(lostRecords[recordIndex].originalId,
                                   object.state.positionKm));
            }
        }
    }
}

void SimulationController::dockAtStation()
{
    timer_.stop();
    elapsedTimer_.invalidate();
    transfer_ = core::PacedTransferExecution{};
    manualFlight_.reset();
    clearSteering();
    const double unloadedMass = cargoHold_.totalMassKg();
    const std::size_t unloadedParts = cargoHold_.components().size();
    (void)campaign_.unloadCargo(cargoHold_);
    salvageField_ = core::buildPrototypeSalvageField();
    lostDebrisOwners_.clear();
    collisionLatch_.clear();
    emergencyTracker_.reset();
    hasActiveTransferPreview_ = false;
    activeTransferPreview_ = core::TransferTrajectoryPreview{};
    // D-122: the cargo transfer panel opens automatically on docking.
    stationScreen_ = StationScreen::Storage;
    stationMenuIndex_ = 0;
    const bool saved = writeSaveFile();
    refreshStationMenu();
    updateBasePowerPresentation();
    refreshVisualization();
    updateSalvagePresentation();
    setFlightComputerMessage(
        QStringLiteral("DOCKED AT BASE. CARGO UNLOADED: %1 KG / %2 PARTS. %3")
            .arg(unloadedMass, 0, 'f', 2)
            .arg(static_cast<int>(unloadedParts))
            .arg(saved
                    ? QStringLiteral("CAMPAIGN SAVED; PREVIOUS SAVE KEPT AS BACKUP.")
                    : QStringLiteral("SAVE FILE UNAVAILABLE.")));
    // Set the state last so observers never see DOCKED before the unload,
    // menu, and save work is complete.
    state_ = State::Docked;
    Q_EMIT stateChanged();
    Q_EMIT telemetryChanged();
    Q_EMIT navigationChanged();
    Q_EMIT flightStatusChanged();
    Q_EMIT salvageChanged();
    Q_EMIT stationMenuChanged();
    Q_EMIT campaignChanged();
    Q_EMIT basePowerChanged();
}

void SimulationController::loseActiveSatellite()
{
    const core::OrbitalState lastState = runtime_.state();
    if (!campaign_.loseActiveSatellite(lastState)) {
        return;
    }
    timer_.stop();
    elapsedTimer_.invalidate();
    transfer_ = core::PacedTransferExecution{};
    manualFlight_.reset();
    clearSteering();
    cargoHold_.clear();
    salvageField_ = core::buildPrototypeSalvageField();
    lostDebrisOwners_.clear();
    collisionLatch_.clear();
    emergencyTracker_.reset();
    hasActiveTransferPreview_ = false;
    activeTransferPreview_ = core::TransferTrajectoryPreview{};
    state_ = State::Docked;
    stationScreen_ = StationScreen::Root;
    stationMenuIndex_ = 0;
    (void)writeSaveFile();
    refreshStationMenu();
    refreshVisualization();
    updateSalvagePresentation();
    setFlightComputerMessage(
        QStringLiteral("SIGNAL LOST. THE SATELLITE IS NOW DEBRIS. ITS PARTS CAN BE RECOVERED ON A LATER SALVAGE PASS."));
    Q_EMIT stateChanged();
    Q_EMIT telemetryChanged();
    Q_EMIT navigationChanged();
    Q_EMIT flightStatusChanged();
    Q_EMIT salvageChanged();
    Q_EMIT stationMenuChanged();
    Q_EMIT campaignChanged();
    Q_EMIT basePowerChanged();
}

void SimulationController::handleCollisionCheck()
{
    core::HangarSatellite *active = campaign_.activeSatellite();
    if (active == nullptr) {
        return;
    }
    const auto contacts = salvageField_.contacts(runtime_.state().positionKm);
    for (const auto &contact : contacts) {
        if (contact.distanceKm <= core::provisional::CollisionRadiusKm) {
            if (collisionLatch_.count(contact.id) != 0) {
                continue;
            }
            collisionLatch_.insert(contact.id);
            const double relativeVx = runtime_.state().velocityKmPerSecond.x
                - contact.velocityKmPerSecond.x;
            const double relativeVy = runtime_.state().velocityKmPerSecond.y
                - contact.velocityKmPerSecond.y;
            const double relativeSpeed = std::hypot(relativeVx, relativeVy);
            // D-129: the collision splits its damage between the frame and the
            // installed parts. D-130: the part share goes to the frame and each
            // installed part; each part's condition warning is checked below.
            const core::CollisionDamageResult damage =
                campaign_.applyCollisionDamage(*active, relativeSpeed);
            if (damage.frameLoss > 0.0 || damage.damagedParts > 0) {
                QString message =
                    QStringLiteral("IMPACT: %1. FRAME CONDITION -%2%.")
                        .arg(QString::fromStdString(contact.name))
                        .arg(damage.frameLoss * 100.0, 0, 'f', 1);
                if (damage.damagedParts > 0
                    && damage.installedPartLossPerPart > 0.0) {
                    message += QStringLiteral(" %1 INSTALLED PART(S) TAKING -%2% EACH.")
                        .arg(damage.damagedParts)
                        .arg(damage.installedPartLossPerPart * 100.0, 0, 'f', 2);
                }
                if (damage.destroyedParts > 0) {
                    QStringList names;
                    for (const std::string &name : damage.destroyedPartNames) {
                        names << QString::fromStdString(name).toUpper();
                    }
                    message += QStringLiteral(" DESTROYED: %1.")
                        .arg(names.join(QStringLiteral(", ")));
                }
                setFlightComputerMessage(message);
                updateConditionWarnings();
                Q_EMIT campaignChanged();
            }
            if (!(active->frameCondition > 0.0)) {
                loseActiveSatellite();
                return;
            }
        } else if (contact.distanceKm > core::provisional::CollisionRadiusKm * 1.5) {
            collisionLatch_.erase(contact.id);
        }
    }
    // D-130: the all-components-below-10% check runs continuously while flying.
    evaluateFlightFailure();
}

void SimulationController::updateConditionWarnings()
{
    const core::HangarSatellite *active = campaign_.activeSatellite();
    if (active == nullptr) {
        return;
    }
    QStringList warnings;
    auto check = [&warnings](const QString &name, double condition,
                             int &storedLevel, bool present) {
        if (!present) {
            storedLevel = 0;
            return;
        }
        const int level = core::conditionWarningLevel(condition);
        if (level > storedLevel) {
            warnings << QStringLiteral("%1 AT %2% (BELOW %3%)")
                .arg(name)
                .arg(condition * 100.0, 0, 'f', 0)
                .arg(core::provisional::ConditionWarningThresholds[
                         static_cast<std::size_t>(level - 1)] * 100.0,
                     0, 'f', 0);
        }
        storedLevel = level;
    };
    check(QStringLiteral("FRAME"), active->frameCondition,
          frameWarningLevel_, true);
    for (std::size_t index = 0; index < active->slots.size(); ++index) {
        const bool present = active->slots[index].has_value();
        check(present ? componentDisplayName(*active->slots[index]).toUpper()
                      : QString(),
              present ? active->slots[index]->condition : 0.0,
              slotWarningLevels_[index], present);
    }
    check(QStringLiteral("PDU"),
          active->pdu.has_value() ? active->pdu->condition : 0.0,
          pduWarningLevel_, active->pdu.has_value());
    if (!warnings.isEmpty()) {
        setFlightComputerMessage(
            QStringLiteral("CONDITION WARNING: %1.")
                .arg(warnings.join(QStringLiteral("; "))));
    }
}

void SimulationController::evaluateFlightFailure()
{
    if (state_ != State::Running && state_ != State::Paused) {
        return;
    }
    const core::HangarSatellite *active = campaign_.activeSatellite();
    if (active != nullptr
        && core::allInstalledComponentsBelowFailureCondition(*active)) {
        loseActiveSatellite();
    }
}

#ifdef ORBIT_ENABLE_TEST_HOOKS
void SimulationController::advanceBasePowerForTest(double simulatedSeconds)
{
    advanceCampaignSimulation(simulatedSeconds);
}

std::uint64_t SimulationController::addCollisionContactForTest(
    const QString &name,
    double relativeVelocityXKmPerS,
    double relativeVelocityYKmPerS)
{
    const core::OrbitalState state = runtime_.state();
    core::SalvageObjectDefinition definition;
    definition.name = name.toStdString();
    definition.sizeClass = core::DebrisSizeClass::Small;
    definition.state.positionKm = state.positionKm;
    definition.state.velocityKmPerSecond = {
        state.velocityKmPerSecond.x - relativeVelocityXKmPerS,
        state.velocityKmPerSecond.y - relativeVelocityYKmPerS,
    };
    core::SalvageYield yield;
    yield.materials.push_back(
        core::MaterialYield{core::CargoMaterial::ScrapMetal, 0.1});
    definition.passYields.push_back(std::move(yield));
    const std::uint64_t id = nextTestCollisionId_++;
    if (!salvageField_.add(id, std::move(definition))) {
        return 0;
    }
    handleCollisionCheck();
    return id;
}

void SimulationController::runCollisionCheckForTest()
{
    handleCollisionCheck();
}

void SimulationController::setFrameConditionForTest(double condition)
{
    core::HangarSatellite *active = campaign_.activeSatellite();
    if (active != nullptr && std::isfinite(condition)) {
        active->frameCondition =
            std::clamp(condition, 0.0, active->frameMaxCondition());
        Q_EMIT campaignChanged();
    }
}

void SimulationController::setPartConditionsForTest(
    double slotCondition,
    double pduCondition)
{
    core::HangarSatellite *active = campaign_.activeSatellite();
    if (active == nullptr) {
        return;
    }
    if (std::isfinite(slotCondition)) {
        for (auto &slot : active->slots) {
            if (slot.has_value()) {
                slot->condition = std::clamp(slotCondition, 0.0, 1.0);
            }
        }
    }
    if (active->pdu.has_value() && std::isfinite(pduCondition)) {
        active->pdu->condition = std::clamp(pduCondition, 0.0, 1.0);
    }
    Q_EMIT campaignChanged();
}

double SimulationController::slotConditionForTest(int slotIndex) const
{
    const core::HangarSatellite *active = campaign_.activeSatellite();
    if (active == nullptr || slotIndex < 0
        || static_cast<std::size_t>(slotIndex) >= active->slots.size()) {
        return 0.0;
    }
    const auto &slot = active->slots[static_cast<std::size_t>(slotIndex)];
    return slot.has_value() ? slot->condition : 0.0;
}

double SimulationController::pduConditionForTest() const
{
    const core::HangarSatellite *active = campaign_.activeSatellite();
    return active != nullptr && active->pdu.has_value()
        ? active->pdu->condition
        : 0.0;
}

void SimulationController::evaluateFlightChecksForTest()
{
    updateConditionWarnings();
    evaluateFlightFailure();
}

int SimulationController::captureSalvageAtForTest(double xKm, double yKm)
{
    if ((state_ != State::Running && state_ != State::Paused)
        || !std::isfinite(xKm) || !std::isfinite(yKm)) {
        return 0;
    }
    core::OrbitalState captureState = runtime_.state();
    captureState.positionKm = {xKm, yKm};
    std::vector<core::SalvageEvent> events;
    if (!salvageField_.processCapturePasses(
            captureState, salvageSettings_.captureRadiusKm,
            cargoHold_, events)) {
        return 0;
    }
    if (!events.empty()) {
        handleSalvageEvents(events);
        updateSalvagePresentation();
        Q_EMIT salvageChanged();
    }
    return static_cast<int>(events.size());
}

void SimulationController::addLostSatelliteRecordForTest(
    const QString &name, double xKm, double yKm)
{
    if (!std::isfinite(xKm) || !std::isfinite(yKm)) {
        return;
    }
    const std::string id = "test-lost-" + std::to_string(
        campaign_.lostSatellites().size() + 1);
    core::HangarSatellite testSatellite = core::createEmptySatellite(
        core::FrameVariant::StandardMetal, id, name.toStdString());
    testSatellite.pdu.reset();
    const core::HangarSatellite starter = core::createStarterSatellite("test-parts");
    testSatellite.slots[6] = starter.slots[6];
    campaign_.hangar().push_back(std::move(testSatellite));
    (void)campaign_.setActiveSatellite(campaign_.hangar().size() - 1);
    const double radius = std::hypot(xKm, yKm);
    const double speed = radius > 0.0
        ? std::sqrt(core::OrbitalSimulation::EarthGravitationalParameterKm3PerSecond2
                    / radius)
        : 0.0;
    const double angle = std::atan2(yKm, xKm);
    const core::OrbitalState lastState{
        {xKm, yKm}, {-speed * std::sin(angle), speed * std::cos(angle)}};
    (void)campaign_.loseActiveSatellite(lastState);
    refreshStationMenu();
    (void)writeSaveFile();
    Q_EMIT stationMenuChanged();
    Q_EMIT campaignChanged();
}

QVariantList SimulationController::lostDebrisIdsForTest(
    const QString &originalId) const
{
    QVariantList result;
    for (const auto &[id, owner] : lostDebrisOwners_) {
        if (owner.first == originalId.toStdString()) {
            result.append(QVariant::fromValue<qulonglong>(id));
        }
    }
    return result;
}

bool SimulationController::captureLostDebrisForTest(qulonglong debrisId)
{
    const auto owner = lostDebrisOwners_.find(static_cast<std::uint64_t>(debrisId));
    if (owner == lostDebrisOwners_.end()
        || (state_ != State::Running && state_ != State::Paused)) {
        return false;
    }
    core::OrbitalState captureState = runtime_.state();
    captureState.positionKm = owner->second.second;
    std::vector<core::SalvageEvent> events;
    if (!salvageField_.processCapturePasses(
            captureState, 0.01, cargoHold_, events) || events.empty()) {
        return false;
    }
    handleSalvageEvents(events);
    updateSalvagePresentation();
    Q_EMIT salvageChanged();
    return true;
}

void SimulationController::dockAtStationForTest()
{
    if (state_ == State::Running || state_ == State::Paused) {
        dockAtStation();
    }
}

void SimulationController::prepareQuitForTest()
{
    prepareForQuit();
}
#endif

void SimulationController::emergencyRepair()
{
    if (state_ != State::Running && state_ != State::Paused) {
        return;
    }
    core::HangarSatellite *active = campaign_.activeSatellite();
    if (active == nullptr) {
        return;
    }
    int bestSlot = -1;
    double bestCondition = 1.0;
    for (std::size_t index = 0; index < active->slots.size(); ++index) {
        if (!active->slots[index].has_value()
            || emergencyTracker_.slotUsed[index]) {
            continue;
        }
        const double condition = active->slots[index]->condition;
        if (condition < bestCondition) {
            bestCondition = condition;
            bestSlot = static_cast<int>(index);
        }
    }
    std::string error;
    bool repaired = false;
    if (bestSlot >= 0) {
        repaired = campaign_.emergencyRepairSlotComponent(
            *active, static_cast<std::size_t>(bestSlot), cargoHold_,
            emergencyTracker_, &error);
        if (repaired) {
            const double condition =
                active->slots[static_cast<std::size_t>(bestSlot)]->condition;
            setFlightComputerMessage(
                QStringLiteral("EMERGENCY REPAIR: %1 NOW AT %2%. ONE REPAIR PER PART PER FLIGHT.")
                    .arg(componentDisplayName(
                             *active->slots[static_cast<std::size_t>(bestSlot)]).toUpper())
                    .arg(condition * 100.0, 0, 'f', 0));
        }
    } else {
        // D-131: the fixed PDU is station-repair only. Destroyed parts leave
        // empty slots and must be replaced.
        error = "Nothing damaged that can still be repaired this flight.";
    }
    if (repaired) {
        updateConditionWarnings();
        updateSalvagePresentation();
        Q_EMIT campaignChanged();
        Q_EMIT salvageChanged();
    } else {
        setFlightComputerMessage(
            QStringLiteral("EMERGENCY REPAIR UNAVAILABLE: %1")
                .arg(QString::fromStdString(error).toUpper()));
    }
}

void SimulationController::requestNewRun()
{
    if (state_ == State::Running || state_ == State::Paused) {
        return;
    }
    state_ = State::Docked;
    stationScreen_ = StationScreen::ConfirmNewRun;
    stationMenuIndex_ = 0;
    refreshStationMenu();
    setFlightComputerMessage(
        QStringLiteral("NEW RUN ERASES ALL PROGRESS. ENTER CONFIRMS. ESC CANCELS."));
    Q_EMIT stateChanged();
    Q_EMIT stationMenuChanged();
    Q_EMIT flightStatusChanged();
}

void SimulationController::newRun()
{
    timer_.stop();
    elapsedTimer_.invalidate();
    campaign_.newRun();
    transfer_ = core::PacedTransferExecution{};
    manualFlight_.reset();
    clearSteering();
    cargoHold_.clear();
    salvageField_ = core::buildPrototypeSalvageField();
    lostDebrisOwners_.clear();
    collisionLatch_.clear();
    emergencyTracker_.reset();
    hasActiveTransferPreview_ = false;
    activeTransferPreview_ = core::TransferTrajectoryPreview{};
    state_ = State::Stowed;
    stationScreen_ = StationScreen::Root;
    stationMenuIndex_ = 0;
    (void)runtime_.reset(initialOrbit());
    refreshStationMenu();
    updateBasePowerPresentation();
    resetTrail();
    refreshVisualization();
    updateSalvagePresentation();
    (void)writeSaveFile();
    setFlightComputerMessage(
        QStringLiteral("NEW RUN. ALL PROGRESS ERASED. ONE BASIC SATELLITE IS IN THE HANGAR. PRESS SPACE TO LAUNCH OR M FOR THE STATION MENU."));
    Q_EMIT stateChanged();
    Q_EMIT telemetryChanged();
    Q_EMIT navigationChanged();
    Q_EMIT flightStatusChanged();
    Q_EMIT salvageChanged();
    Q_EMIT stationMenuChanged();
    Q_EMIT campaignChanged();
    Q_EMIT basePowerChanged();
}

} // namespace orbit::app
