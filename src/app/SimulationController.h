#pragma once

#include "core/OrbitalRuntime.h"

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace orbit::app {

// Qt-facing adapter for the headless orbital runtime. It owns event-loop
// scheduling and publishes read-only orbital telemetry to QML.
class SimulationController final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double fixedStepHz READ fixedStepHz CONSTANT)
    Q_PROPERTY(double simulationTimeSeconds READ simulationTimeSeconds NOTIFY telemetryChanged)
    Q_PROPERTY(qulonglong totalSteps READ totalSteps NOTIFY telemetryChanged)
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY stateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY stateChanged)
    Q_PROPERTY(bool isDeployed READ isDeployed NOTIFY stateChanged)
    Q_PROPERTY(double satelliteXKm READ satelliteXKm NOTIFY telemetryChanged)
    Q_PROPERTY(double satelliteYKm READ satelliteYKm NOTIFY telemetryChanged)
    Q_PROPERTY(double orbitalRadiusKm READ orbitalRadiusKm NOTIFY telemetryChanged)
    Q_PROPERTY(double speedKmPerSecond READ speedKmPerSecond NOTIFY telemetryChanged)

public:
    explicit SimulationController(QObject *parent = nullptr);

    [[nodiscard]] double fixedStepHz() const noexcept;
    [[nodiscard]] double simulationTimeSeconds() const noexcept;
    [[nodiscard]] qulonglong totalSteps() const noexcept;
    [[nodiscard]] QString state() const;
    [[nodiscard]] bool isRunning() const noexcept;
    [[nodiscard]] bool isPaused() const noexcept;
    [[nodiscard]] bool isDeployed() const noexcept;
    [[nodiscard]] double satelliteXKm() const noexcept;
    [[nodiscard]] double satelliteYKm() const noexcept;
    [[nodiscard]] double orbitalRadiusKm() const noexcept;
    [[nodiscard]] double speedKmPerSecond() const noexcept;

    Q_INVOKABLE void deploySatellite();
    Q_INVOKABLE void startSimulation();
    Q_INVOKABLE void pauseSimulation();
    Q_INVOKABLE void resumeSimulation();
    Q_INVOKABLE void stopSimulation();

signals:
    void telemetryChanged();
    void stateChanged();

private:
    enum class State { Stowed, Running, Paused };
    [[nodiscard]] static core::OrbitalState initialOrbit() noexcept;
    void onTimerTick();

    core::OrbitalRuntime runtime_;
    QTimer timer_;
    QElapsedTimer elapsedTimer_;
    State state_ = State::Stowed;
};

} // namespace orbit::app
