#pragma once
#include "core/SimulationClock.h"
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>
namespace orbit::app {
// Qt-facing runtime adapter. The core clock remains independent of Qt;
// this class owns event-loop scheduling and exposes read-only telemetry.
class SimulationController final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double fixedStepHz READ fixedStepHz CONSTANT)
    Q_PROPERTY(double simulationTimeSeconds READ simulationTimeSeconds NOTIFY telemetryChanged)
    Q_PROPERTY(qulonglong totalSteps READ totalSteps NOTIFY telemetryChanged)
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY stateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY stateChanged)
public:
    explicit SimulationController(QObject *parent = nullptr);
    [[nodiscard]] double fixedStepHz() const noexcept;
    [[nodiscard]] double simulationTimeSeconds() const noexcept;
    [[nodiscard]] qulonglong totalSteps() const noexcept;
    [[nodiscard]] QString state() const;
    [[nodiscard]] bool isRunning() const noexcept;
    [[nodiscard]] bool isPaused() const noexcept;
    Q_INVOKABLE void startSimulation();
    Q_INVOKABLE void pauseSimulation();
    Q_INVOKABLE void resumeSimulation();
    Q_INVOKABLE void stopSimulation();
signals:
    void telemetryChanged();
    void stateChanged();
private:
    enum class State { Stopped, Running, Paused };
    void onTimerTick();
    core::SimulationClock clock_;
    QTimer timer_;
    QElapsedTimer elapsedTimer_;
    State state_ = State::Stopped;
};
} // namespace orbit::app
