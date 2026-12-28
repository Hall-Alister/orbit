#pragma once

#include "core/SimulationClock.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace orbit::app {

// Qt-facing adapter for the Qt-independent simulation clock.
// The application loop advances it; QML receives read-only telemetry.
class SimulationController final : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(double fixedStepHz READ fixedStepHz CONSTANT)
    Q_PROPERTY(double simulationTimeSeconds READ simulationTimeSeconds NOTIFY telemetryChanged)
    Q_PROPERTY(qulonglong totalSteps READ totalSteps NOTIFY telemetryChanged)

public:
    explicit SimulationController(QObject *parent = nullptr);

    [[nodiscard]] double fixedStepHz() const noexcept;
    [[nodiscard]] double simulationTimeSeconds() const noexcept;
    [[nodiscard]] qulonglong totalSteps() const noexcept;

    // Called by the application update loop, never by QML.
    void advanceFrame(double frameDeltaSeconds) noexcept;

signals:
    void telemetryChanged();

private:
    core::SimulationClock clock_;
};

} // namespace orbit::app
