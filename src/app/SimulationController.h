#pragma once

#include "core/BaseCampaign.h"
#include "core/CargoHold.h"
#include "core/ComponentCatalog.h"
#include "core/FlightCommandController.h"
#include "core/ManualFlightController.h"
#include "core/OrbitalElements.h"
#include "core/OrbitalRuntime.h"
#include "core/OrbitalTrajectory.h"
#include "core/PacedTransferExecution.h"
#include "core/PropellantTank.h"
#include "core/PrototypeNavigation.h"
#include "core/PrototypeSalvage.h"
#include "core/SalvageField.h"

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace orbit::app {

// Qt-facing adapter for the headless orbital runtime. It owns event-loop
// scheduling, publishes telemetry and presentation paths, and translates
// application input into core flight-command intent, manual thrust, and
// prototype transfer selection.
class SimulationController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double fixedStepHz READ fixedStepHz CONSTANT)
    Q_PROPERTY(double coastTimeScale READ coastTimeScale CONSTANT)
    Q_PROPERTY(double simulationTimeSeconds READ simulationTimeSeconds NOTIFY telemetryChanged)
    Q_PROPERTY(qulonglong totalSteps READ totalSteps NOTIFY telemetryChanged)
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY stateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY stateChanged)
    Q_PROPERTY(bool isDeployed READ isDeployed NOTIFY stateChanged)
    Q_PROPERTY(QString steeringIntent READ steeringIntent NOTIFY steeringIntentChanged)
    Q_PROPERTY(QString thrustState READ thrustState NOTIFY flightStatusChanged)
    Q_PROPERTY(bool isManualBurnActive READ isManualBurnActive NOTIFY flightStatusChanged)
    Q_PROPERTY(bool isManualFuelExhausted READ isManualFuelExhausted NOTIFY flightStatusChanged)
    Q_PROPERTY(QString flightComputerMessage READ flightComputerMessage NOTIFY flightComputerMessageChanged)
    Q_PROPERTY(double thrustAccelerationXKmPerSecondSquared READ thrustAccelerationXKmPerSecondSquared NOTIFY telemetryChanged)
    Q_PROPERTY(double thrustAccelerationYKmPerSecondSquared READ thrustAccelerationYKmPerSecondSquared NOTIFY telemetryChanged)
    Q_PROPERTY(double satelliteXKm READ satelliteXKm NOTIFY telemetryChanged)
    Q_PROPERTY(double satelliteYKm READ satelliteYKm NOTIFY telemetryChanged)
    Q_PROPERTY(double satelliteVelocityXKmPerSecond READ satelliteVelocityXKmPerSecond NOTIFY telemetryChanged)
    Q_PROPERTY(double satelliteVelocityYKmPerSecond READ satelliteVelocityYKmPerSecond NOTIFY telemetryChanged)
    Q_PROPERTY(double orbitalRadiusKm READ orbitalRadiusKm NOTIFY telemetryChanged)
    Q_PROPERTY(double speedKmPerSecond READ speedKmPerSecond NOTIFY telemetryChanged)
    Q_PROPERTY(double eccentricity READ eccentricity NOTIFY telemetryChanged)
    Q_PROPERTY(double periapsisDistanceKm READ periapsisDistanceKm NOTIFY telemetryChanged)
    Q_PROPERTY(double apoapsisDistanceKm READ apoapsisDistanceKm NOTIFY telemetryChanged)
    Q_PROPERTY(bool hasApoapsis READ hasApoapsis NOTIFY telemetryChanged)
    Q_PROPERTY(double orbitalPeriodSeconds READ orbitalPeriodSeconds NOTIFY telemetryChanged)
    Q_PROPERTY(bool hasOrbitalPeriod READ hasOrbitalPeriod NOTIFY telemetryChanged)
    Q_PROPERTY(double propellantMassKg READ propellantMassKg NOTIFY telemetryChanged)
    Q_PROPERTY(double propellantCapacityKg READ propellantCapacityKg NOTIFY telemetryChanged)
    Q_PROPERTY(double captureRadiusKm READ captureRadiusKm CONSTANT)
    Q_PROPERTY(double cargoCapacityKg READ cargoCapacityKg CONSTANT)
    Q_PROPERTY(double cargoMassKg READ cargoMassKg NOTIFY salvageChanged)
    Q_PROPERTY(double cargoRemainingKg READ cargoRemainingKg NOTIFY salvageChanged)
    Q_PROPERTY(double totalSatelliteMassKg READ totalSatelliteMassKg NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantList debrisContacts READ debrisContacts NOTIFY salvageChanged)
    Q_PROPERTY(QVariantList cargoMaterialEntries READ cargoMaterialEntries NOTIFY salvageChanged)
    Q_PROPERTY(QVariantList cargoComponentEntries READ cargoComponentEntries NOTIFY salvageChanged)
    Q_PROPERTY(QString nearestDebrisName READ nearestDebrisName NOTIFY salvageChanged)
    Q_PROPERTY(double nearestDebrisDistanceKm READ nearestDebrisDistanceKm NOTIFY salvageChanged)
    Q_PROPERTY(QString nearestDebrisDetail READ nearestDebrisDetail NOTIFY salvageChanged)
    Q_PROPERTY(QVariantList currentOrbitPathKm READ currentOrbitPathKm NOTIFY visualizationChanged)
    Q_PROPERTY(QVariantList selectedTransferArcKm READ selectedTransferArcKm NOTIFY visualizationChanged)
    Q_PROPERTY(QVariantList selectedTransferOrbitKm READ selectedTransferOrbitKm NOTIFY visualizationChanged)
    Q_PROPERTY(QVariantList otherTransferArcKm READ otherTransferArcKm NOTIFY visualizationChanged)
    Q_PROPERTY(QVariantList otherTransferOrbitKm READ otherTransferOrbitKm NOTIFY visualizationChanged)
    Q_PROPERTY(QVariantList flightTrailKm READ flightTrailKm NOTIFY visualizationChanged)
    Q_PROPERTY(bool hasSelectedTransferPreview READ hasSelectedTransferPreview NOTIFY visualizationChanged)
    Q_PROPERTY(double selectedTransferPostEccentricity READ selectedTransferPostEccentricity NOTIFY visualizationChanged)
    Q_PROPERTY(double selectedTransferPostPeriapsisKm READ selectedTransferPostPeriapsisKm NOTIFY visualizationChanged)
    Q_PROPERTY(double selectedTransferPostApoapsisKm READ selectedTransferPostApoapsisKm NOTIFY visualizationChanged)
    Q_PROPERTY(bool hasSelectedTransferPostApoapsis READ hasSelectedTransferPostApoapsis NOTIFY visualizationChanged)
    Q_PROPERTY(QString selectedTransferName READ selectedTransferName NOTIFY navigationChanged)
    Q_PROPERTY(QString selectedTransferDescription READ selectedTransferDescription NOTIFY navigationChanged)
    Q_PROPERTY(QString selectedTransferDirection READ selectedTransferDirection NOTIFY navigationChanged)
    Q_PROPERTY(qulonglong selectedTransferSteps READ selectedTransferSteps NOTIFY navigationChanged)
    Q_PROPERTY(double selectedTransferPropellantKg READ selectedTransferPropellantKg NOTIFY navigationChanged)
    Q_PROPERTY(double selectedTransferRealSeconds READ selectedTransferRealSeconds NOTIFY navigationChanged)
    Q_PROPERTY(bool selectedTransferAvailable READ selectedTransferAvailable NOTIFY navigationChanged)
    Q_PROPERTY(bool canCommitTransfer READ canCommitTransfer NOTIFY navigationChanged)
    Q_PROPERTY(bool isTransferActive READ isTransferActive NOTIFY navigationChanged)
    Q_PROPERTY(QString transferState READ transferState NOTIFY navigationChanged)
    Q_PROPERTY(double transferProgress READ transferProgress NOTIFY navigationChanged)

    // Milestone C station and campaign presentation.
    Q_PROPERTY(bool isDocked READ isDocked NOTIFY stateChanged)
    Q_PROPERTY(QString stationScreen READ stationScreen NOTIFY stationMenuChanged)
    Q_PROPERTY(QString stationHeader READ stationHeader NOTIFY stationMenuChanged)
    Q_PROPERTY(QVariantList stationMenuItems READ stationMenuItems NOTIFY stationMenuChanged)
    Q_PROPERTY(int stationMenuIndex READ stationMenuIndex NOTIFY stationMenuChanged)
    Q_PROPERTY(double basePowerFraction READ basePowerFraction NOTIFY basePowerChanged)
    Q_PROPERTY(bool basePowerWarning READ basePowerWarning NOTIFY basePowerChanged)
    Q_PROPERTY(QString basePowerText READ basePowerText NOTIFY basePowerChanged)
    Q_PROPERTY(QString frameConditionText READ frameConditionText NOTIFY campaignChanged)
    Q_PROPERTY(double frameConditionPercent READ frameConditionPercent NOTIFY campaignChanged)
    Q_PROPERTY(QVariantList componentConditionEntries READ componentConditionEntries
               NOTIFY campaignChanged)
    Q_PROPERTY(QVariantList lostSatelliteEntries READ lostSatelliteEntries
               NOTIFY campaignChanged)

public:
    explicit SimulationController(QObject *parent = nullptr);

    [[nodiscard]] double fixedStepHz() const noexcept;
    [[nodiscard]] double coastTimeScale() const noexcept;
    [[nodiscard]] double simulationTimeSeconds() const noexcept;
    [[nodiscard]] qulonglong totalSteps() const noexcept;
    [[nodiscard]] QString state() const;
    [[nodiscard]] bool isRunning() const noexcept;
    [[nodiscard]] bool isPaused() const noexcept;
    [[nodiscard]] bool isDeployed() const noexcept;
    [[nodiscard]] QString steeringIntent() const;
    [[nodiscard]] QString thrustState() const;
    [[nodiscard]] bool isManualBurnActive() const noexcept;
    [[nodiscard]] bool isManualFuelExhausted() const noexcept;
    [[nodiscard]] QString flightComputerMessage() const;
    [[nodiscard]] double thrustAccelerationXKmPerSecondSquared() const noexcept;
    [[nodiscard]] double thrustAccelerationYKmPerSecondSquared() const noexcept;
    [[nodiscard]] double satelliteXKm() const noexcept;
    [[nodiscard]] double satelliteYKm() const noexcept;
    [[nodiscard]] double satelliteVelocityXKmPerSecond() const noexcept;
    [[nodiscard]] double satelliteVelocityYKmPerSecond() const noexcept;
    [[nodiscard]] double orbitalRadiusKm() const noexcept;
    [[nodiscard]] double speedKmPerSecond() const noexcept;
    [[nodiscard]] double eccentricity() const noexcept;
    [[nodiscard]] double periapsisDistanceKm() const noexcept;
    [[nodiscard]] double apoapsisDistanceKm() const noexcept;
    [[nodiscard]] bool hasApoapsis() const noexcept;
    [[nodiscard]] double orbitalPeriodSeconds() const noexcept;
    [[nodiscard]] bool hasOrbitalPeriod() const noexcept;
    [[nodiscard]] double propellantMassKg() const noexcept;
    [[nodiscard]] double propellantCapacityKg() const noexcept;
    [[nodiscard]] double captureRadiusKm() const noexcept;
    [[nodiscard]] double cargoCapacityKg() const noexcept;
    [[nodiscard]] double cargoMassKg() const noexcept;
    [[nodiscard]] double cargoRemainingKg() const noexcept;
    [[nodiscard]] double totalSatelliteMassKg() const noexcept;
    [[nodiscard]] QVariantList debrisContacts() const;
    [[nodiscard]] QVariantList cargoMaterialEntries() const;
    [[nodiscard]] QVariantList cargoComponentEntries() const;
    [[nodiscard]] QString nearestDebrisName() const;
    [[nodiscard]] double nearestDebrisDistanceKm() const noexcept;
    [[nodiscard]] QString nearestDebrisDetail() const;
    [[nodiscard]] QVariantList currentOrbitPathKm() const;
    [[nodiscard]] QVariantList selectedTransferArcKm() const;
    [[nodiscard]] QVariantList selectedTransferOrbitKm() const;
    [[nodiscard]] QVariantList otherTransferArcKm() const;
    [[nodiscard]] QVariantList otherTransferOrbitKm() const;
    [[nodiscard]] QVariantList flightTrailKm() const;
    [[nodiscard]] bool hasSelectedTransferPreview() const noexcept;
    [[nodiscard]] double selectedTransferPostEccentricity() const noexcept;
    [[nodiscard]] double selectedTransferPostPeriapsisKm() const noexcept;
    [[nodiscard]] double selectedTransferPostApoapsisKm() const noexcept;
    [[nodiscard]] bool hasSelectedTransferPostApoapsis() const noexcept;
    [[nodiscard]] QString selectedTransferName() const;
    [[nodiscard]] QString selectedTransferDescription() const;
    [[nodiscard]] QString selectedTransferDirection() const;
    [[nodiscard]] qulonglong selectedTransferSteps() const noexcept;
    [[nodiscard]] double selectedTransferPropellantKg() const noexcept;
    [[nodiscard]] double selectedTransferRealSeconds() const noexcept;
    [[nodiscard]] bool selectedTransferAvailable() const noexcept;
    [[nodiscard]] bool canCommitTransfer() const noexcept;
    [[nodiscard]] bool isTransferActive() const noexcept;
    [[nodiscard]] QString transferState() const;
    [[nodiscard]] double transferProgress() const noexcept;

    [[nodiscard]] bool isDocked() const noexcept;
    [[nodiscard]] QString stationScreen() const;
    [[nodiscard]] QString stationHeader() const;
    [[nodiscard]] QVariantList stationMenuItems() const;
    [[nodiscard]] int stationMenuIndex() const noexcept;
    [[nodiscard]] double basePowerFraction() const noexcept;
    [[nodiscard]] bool basePowerWarning() const noexcept;
    [[nodiscard]] QString basePowerText() const;
    [[nodiscard]] QString frameConditionText() const;
    [[nodiscard]] double frameConditionPercent() const noexcept;
    [[nodiscard]] QVariantList componentConditionEntries() const;
    [[nodiscard]] QVariantList lostSatelliteEntries() const;

    Q_INVOKABLE void setSteeringLeft();
    Q_INVOKABLE void setSteeringRight();
    Q_INVOKABLE void clearSteering();
    Q_INVOKABLE void toggleSimulation();
    Q_INVOKABLE void selectPreviousTransfer();
    Q_INVOKABLE void selectNextTransfer();
    Q_INVOKABLE void commitSelectedTransfer();
    Q_INVOKABLE void cancelTransfer();
    Q_INVOKABLE void deploySatellite();
    Q_INVOKABLE void startSimulation();
    Q_INVOKABLE void pauseSimulation();
    Q_INVOKABLE void resumeSimulation();
    Q_INVOKABLE void stopSimulation();

    // Milestone C keyboard-driven station menu and actions.
    Q_INVOKABLE void launchExpedition();
    Q_INVOKABLE void openStationMenu();
    Q_INVOKABLE void toggleStationMenu();
    Q_INVOKABLE void openSettings();
    Q_INVOKABLE void menuUp();
    Q_INVOKABLE void menuDown();
    Q_INVOKABLE void menuActivate();
    Q_INVOKABLE void menuBack();
    Q_INVOKABLE void emergencyRepair();
    Q_INVOKABLE void saveGame();
    Q_INVOKABLE void newRun();
    Q_INVOKABLE void requestNewRun();
    Q_INVOKABLE void loadSavedCampaign();
    Q_INVOKABLE void quitApplication();

#ifdef ORBIT_ENABLE_TEST_HOOKS
    // Deterministic test hooks. Only the controller test target enables them;
    // they are not part of the application or QML API.
    void advanceBasePowerForTest(double simulatedSeconds);
    std::uint64_t addCollisionContactForTest(
        const QString &name,
        double relativeVelocityXKmPerS,
        double relativeVelocityYKmPerS);
    void runCollisionCheckForTest();
    void setFrameConditionForTest(double condition);
    void setPartConditionsForTest(double slotCondition, double pduCondition);
    [[nodiscard]] double slotConditionForTest(int slotIndex) const;
    [[nodiscard]] double pduConditionForTest() const;
    void evaluateFlightChecksForTest();
    int captureSalvageAtForTest(double xKm, double yKm);
    void addLostSatelliteRecordForTest(const QString &name, double xKm, double yKm);
    [[nodiscard]] QVariantList lostDebrisIdsForTest(const QString &originalId) const;
    bool captureLostDebrisForTest(qulonglong debrisId);
    void dockAtStationForTest();
    void prepareQuitForTest();
#endif

Q_SIGNALS:
    void telemetryChanged();
    void stateChanged();
    void steeringIntentChanged();
    void flightStatusChanged();
    void flightComputerMessageChanged();
    void navigationChanged();
    void visualizationChanged();
    void salvageChanged();
    void stationMenuChanged();
    void campaignChanged();
    void basePowerChanged();

private:
    enum class State { Stowed, Running, Paused, Docked };
    enum class StationScreen {
        Root,
        Hangar,
        Storage,
        Shop,
        Repair,
        Launch,
        Achievements,
        EasterEggs,
        Settings,
        ConfirmNewRun
    };
    struct MenuItem final {
        QString id;
        QString label;
        QString detail;
    };
    [[nodiscard]] static core::OrbitalState initialOrbit() noexcept;
    [[nodiscard]] static QString transferStateName(
        core::PacedTransferExecution::Status status);
    [[nodiscard]] static QVariantList toPointList(
        const std::vector<core::Vector2> &points);
    [[nodiscard]] core::PrototypeTransferPlan selectedTransferPlan() const noexcept;
    [[nodiscard]] core::PrototypeNavigationSettings flightNavigationSettings() const noexcept;
    void resetPrototypeNavigationState();
    void resetTrail() noexcept;
    void appendTrailPoint();
    void refreshVisualization();
    void updateSalvagePresentation();
    void handleSalvageEvents(const std::vector<core::SalvageEvent> &events);
    void setFlightComputerMessage(const QString &message);
    void setSteering(core::LateralSteeringDirection direction);
    void onTimerTick();

    // Milestone C helpers.
    void dockAtStation();
    void loseActiveSatellite();
    void handleCollisionCheck();
    void updateConditionWarnings();
    void evaluateFlightFailure();
    void prepareForQuit();
    void advanceCampaignSimulation(double simulatedSeconds);
    void updateBasePowerPresentation();
    bool writeSaveFile();
    void refreshStationMenu();
    void setStationScreen(StationScreen screen);
    [[nodiscard]] QString satelliteSummary(const core::HangarSatellite &satellite) const;
    [[nodiscard]] QString kitSummary(const core::HangarSatellite &satellite) const;
    void setRepairTarget(const QString &target);
    void applyRepair(core::RepairSize size);
    void addLostSalvageToField();
    void processRecoveredLostDebris(const std::vector<core::SalvageEvent> &events);

    core::OrbitalRuntime runtime_;
    core::PropellantTank propellantTank_;
    core::PacedTransferExecution transfer_;
    core::ManualFlightController manualFlight_;
    core::FlightCommandController flightCommands_;
    core::PrototypeNavigationSettings navigationSettings_;
    core::TransferPacingSettings pacingSettings_;
    core::PrototypeSalvageSettings salvageSettings_;
    core::CargoHold cargoHold_;
    core::SalvageField salvageField_;
    core::TransferTrajectoryPreview activeTransferPreview_;
    bool hasActiveTransferPreview_ = false;
    QVariantList currentOrbitPathKm_;
    QVariantList selectedTransferArcKm_;
    QVariantList selectedTransferOrbitKm_;
    QVariantList otherTransferArcKm_;
    QVariantList otherTransferOrbitKm_;
    QVariantList flightTrailKm_;
    QVariantList debrisContacts_;
    QVariantList cargoMaterialEntries_;
    QVariantList cargoComponentEntries_;
    QString nearestDebrisName_;
    QString nearestDebrisDetail_;
    double nearestDebrisDistanceKm_ = 0.0;
    double salvagePresentationAccumulatorSeconds_ = 0.0;
    double salvageNotifyAccumulatorSeconds_ = 0.0;
    bool hasSelectedTransferPreview_ = false;
    double selectedTransferPostEccentricity_ = 0.0;
    double selectedTransferPostPeriapsisKm_ = 0.0;
    double selectedTransferPostApoapsisKm_ = 0.0;
    bool hasSelectedTransferPostApoapsis_ = false;
    QString flightComputerMessage_;
    QTimer timer_;
    QElapsedTimer elapsedTimer_;
    State state_ = State::Stowed;
    core::BaseCampaign campaign_;
    core::EmergencyRepairTracker emergencyTracker_;
    std::vector<MenuItem> currentMenu_;
    QVariantList stationMenuItems_;
    StationScreen stationScreen_ = StationScreen::Root;
    QString stationHeader_;
    int stationMenuIndex_ = 0;
    QString repairTarget_;
    std::set<std::uint64_t> collisionLatch_;
    std::map<std::uint64_t, std::pair<std::string, core::Vector2>> lostDebrisOwners_;
    QString basePowerText_;
    bool basePowerWarningAnnounced_ = false;
    int frameWarningLevel_ = 0;
    std::array<int, core::StarterFrameSlotCount> slotWarningLevels_{};
    int pduWarningLevel_ = 0;
    int selectedTransferIndex_ = 0;
    bool hasLastTrailPoint_ = false;
    core::Vector2 lastTrailPointKm_{};
    double previewRefreshAccumulatorSeconds_ = 0.0;
#ifdef ORBIT_ENABLE_TEST_HOOKS
    std::uint64_t nextTestCollisionId_ = 900000;
#endif
};

} // namespace orbit::app
