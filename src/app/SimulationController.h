#pragma once

#include "core/FlightCommandController.h"
#include "core/OrbitalElements.h"
#include "core/OrbitalRuntime.h"
#include "core/PacedTransferExecution.h"
#include "core/PropellantTank.h"
#include "core/PrototypeNavigation.h"

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace orbit::app {

// Qt-facing adapter for the headless orbital runtime. It owns event-loop
// scheduling, publishes telemetry, and translates application input into
// core flight-command intent and prototype transfer selection.
class SimulationController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double fixedStepHz READ fixedStepHz CONSTANT)
    Q_PROPERTY(double simulationTimeSeconds READ simulationTimeSeconds NOTIFY telemetryChanged)
    Q_PROPERTY(qulonglong totalSteps READ totalSteps NOTIFY telemetryChanged)
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY stateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY stateChanged)
    Q_PROPERTY(bool isDeployed READ isDeployed NOTIFY stateChanged)
    Q_PROPERTY(QString steeringIntent READ steeringIntent NOTIFY steeringIntentChanged)
    Q_PROPERTY(double satelliteXKm READ satelliteXKm NOTIFY telemetryChanged)
    Q_PROPERTY(double satelliteYKm READ satelliteYKm NOTIFY telemetryChanged)
    Q_PROPERTY(double orbitalRadiusKm READ orbitalRadiusKm NOTIFY telemetryChanged)
    Q_PROPERTY(double speedKmPerSecond READ speedKmPerSecond NOTIFY telemetryChanged)
    Q_PROPERTY(double eccentricity READ eccentricity NOTIFY telemetryChanged)
    Q_PROPERTY(double periapsisDistanceKm READ periapsisDistanceKm NOTIFY telemetryChanged)
    Q_PROPERTY(double apoapsisDistanceKm READ apoapsisDistanceKm NOTIFY telemetryChanged)
    Q_PROPERTY(bool hasApoapsis READ hasApoapsis NOTIFY telemetryChanged)
    Q_PROPERTY(double orbitalPeriodSeconds READ orbitalPeriodSeconds NOTIFY telemetryChanged)
    Q_PROPERTY(bool hasOrbitalPeriod READ hasOrbitalPeriod NOTIFY telemetryChanged)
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
    Q_PROPERTY(double propellantMassKg READ propellantMassKg NOTIFY navigationChanged)
    Q_PROPERTY(double propellantCapacityKg READ propellantCapacityKg NOTIFY navigationChanged)

public:
    explicit SimulationController(QObject *parent = nullptr);

    [[nodiscard]] double fixedStepHz() const noexcept;
    [[nodiscard]] double simulationTimeSeconds() const noexcept;
    [[nodiscard]] qulonglong totalSteps() const noexcept;
    [[nodiscard]] QString state() const;
    [[nodiscard]] bool isRunning() const noexcept;
    [[nodiscard]] bool isPaused() const noexcept;
    [[nodiscard]] bool isDeployed() const noexcept;
    [[nodiscard]] QString steeringIntent() const;
    [[nodiscard]] double satelliteXKm() const noexcept;
    [[nodiscard]] double satelliteYKm() const noexcept;
    [[nodiscard]] double orbitalRadiusKm() const noexcept;
    [[nodiscard]] double speedKmPerSecond() const noexcept;
    [[nodiscard]] double eccentricity() const noexcept;
    [[nodiscard]] double periapsisDistanceKm() const noexcept;
    [[nodiscard]] double apoapsisDistanceKm() const noexcept;
    [[nodiscard]] bool hasApoapsis() const noexcept;
    [[nodiscard]] double orbitalPeriodSeconds() const noexcept;
    [[nodiscard]] bool hasOrbitalPeriod() const noexcept;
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
    [[nodiscard]] double propellantMassKg() const noexcept;
    [[nodiscard]] double propellantCapacityKg() const noexcept;

    Q_INVOKABLE void setSteeringLeft();
    Q_INVOKABLE void setSteeringRight();
    Q_INVOKABLE void clearSteering();
    Q_INVOKABLE void selectPreviousTransfer();
    Q_INVOKABLE void selectNextTransfer();
    Q_INVOKABLE void commitSelectedTransfer();
    Q_INVOKABLE void cancelTransfer();
    Q_INVOKABLE void deploySatellite();
    Q_INVOKABLE void startSimulation();
    Q_INVOKABLE void pauseSimulation();
    Q_INVOKABLE void resumeSimulation();
    Q_INVOKABLE void stopSimulation();

signals:
    void telemetryChanged();
    void stateChanged();
    void steeringIntentChanged();
    void navigationChanged();

private:
    enum class State { Stowed, Running, Paused };
    [[nodiscard]] static core::OrbitalState initialOrbit() noexcept;
    [[nodiscard]] static QString transferStateName(
        core::PacedTransferExecution::Status status);
    [[nodiscard]] core::PrototypeTransferPlan selectedTransferPlan() const noexcept;
    void resetPrototypeNavigationState() noexcept;
    void setSteering(core::LateralSteeringDirection direction);
    void onTimerTick();

    core::OrbitalRuntime runtime_;
    core::PropellantTank propellantTank_;
    core::PacedTransferExecution transfer_;
    core::FlightCommandController flightCommands_;
    core::PrototypeNavigationSettings navigationSettings_;
    core::TransferPacingSettings pacingSettings_;
    QTimer timer_;
    QElapsedTimer elapsedTimer_;
    State state_ = State::Stowed;
    int selectedTransferIndex_ = 0;
};

} // namespace orbit::app
