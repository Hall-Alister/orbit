#include "app/SimulationController.h"
#include <QtTest/QtTest>
class SimulationControllerTests final : public QObject {
    Q_OBJECT
private slots:
    void startsAndAdvancesClock()
    {
        orbit::app::SimulationController controller;
        QCOMPARE(controller.state(), QStringLiteral("STOPPED"));
        QVERIFY(!controller.isRunning());
        QVERIFY(!controller.isPaused());
        controller.startSimulation();
        QVERIFY(controller.isRunning());
        QCOMPARE(controller.state(), QStringLiteral("RUNNING"));
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
    }
    void pauseFreezesAndResumeContinuesClock()
    {
        orbit::app::SimulationController controller;
        controller.startSimulation();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        controller.pauseSimulation();
        QVERIFY(controller.isPaused());
        QCOMPARE(controller.state(), QStringLiteral("PAUSED"));
        const qulonglong pausedSteps = controller.totalSteps();
        QTest::qWait(40);
        QCOMPARE(controller.totalSteps(), pausedSteps);
        controller.resumeSimulation();
        QVERIFY(controller.isRunning());
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > pausedSteps, 1000);
        controller.stopSimulation();
    }
    void stopResetsClockAndState()
    {
        orbit::app::SimulationController controller;
        controller.startSimulation();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        controller.stopSimulation();
        QCOMPARE(controller.state(), QStringLiteral("STOPPED"));
        QVERIFY(!controller.isRunning());
        QVERIFY(!controller.isPaused());
        QCOMPARE(controller.totalSteps(), qulonglong(0));
        QCOMPARE(controller.simulationTimeSeconds(), 0.0);
    }
    void startWhileRunningDoesNotResetClock()
    {
        orbit::app::SimulationController controller;
        controller.startSimulation();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        const qulonglong before = controller.totalSteps();
        controller.startSimulation();
        QVERIFY(controller.totalSteps() >= before);
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > before, 1000);
    }
};
QTEST_GUILESS_MAIN(SimulationControllerTests)
#include "test_simulation_controller.moc"
