#include "app/SimulationController.h"

#include <QtTest/QtTest>

#include <cmath>

class SimulationControllerTests final : public QObject {
    Q_OBJECT

private slots:
    void startsStowed()
    {
        orbit::app::SimulationController controller;
        QCOMPARE(controller.state(), QStringLiteral("STOWED"));
        QVERIFY(!controller.isRunning());
        QVERIFY(!controller.isPaused());
        QVERIFY(!controller.isDeployed());
        QCOMPARE(controller.totalSteps(), qulonglong(0));
    }

    void deploysAndAdvancesOrbitalState()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();

        QVERIFY(controller.isRunning());
        QVERIFY(controller.isDeployed());
        QCOMPARE(controller.state(), QStringLiteral("RUNNING"));
        QCOMPARE(controller.satelliteXKm(), 7000.0);
        QCOMPARE(controller.satelliteYKm(), 0.0);
        QVERIFY(controller.speedKmPerSecond() > 7.0);
        QVERIFY(controller.speedKmPerSecond() < 8.0);

        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        QVERIFY(controller.satelliteYKm() > 0.0);
        QVERIFY(std::abs(controller.orbitalRadiusKm() - 7000.0) < 0.01);
    }

    void pauseFreezesAndResumeContinuesOrbit()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);

        controller.pauseSimulation();
        QVERIFY(controller.isPaused());
        QCOMPARE(controller.state(), QStringLiteral("PAUSED"));
        const qulonglong pausedSteps = controller.totalSteps();
        const double pausedY = controller.satelliteYKm();
        QTest::qWait(40);
        QCOMPARE(controller.totalSteps(), pausedSteps);
        QCOMPARE(controller.satelliteYKm(), pausedY);

        controller.resumeSimulation();
        QVERIFY(controller.isRunning());
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > pausedSteps, 1000);
        QVERIFY(controller.satelliteYKm() > pausedY);
        controller.stopSimulation();
    }

    void stopResetsOrbitAndState()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        controller.stopSimulation();

        QCOMPARE(controller.state(), QStringLiteral("STOWED"));
        QVERIFY(!controller.isRunning());
        QVERIFY(!controller.isPaused());
        QVERIFY(!controller.isDeployed());
        QCOMPARE(controller.totalSteps(), qulonglong(0));
        QCOMPARE(controller.simulationTimeSeconds(), 0.0);
        QCOMPARE(controller.satelliteXKm(), 7000.0);
        QCOMPARE(controller.satelliteYKm(), 0.0);
    }

    void deployWhileRunningDoesNotResetOrbit()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        const qulonglong before = controller.totalSteps();
        const double beforeY = controller.satelliteYKm();

        controller.deploySatellite();
        QVERIFY(controller.totalSteps() >= before);
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > before, 1000);
        QVERIFY(controller.satelliteYKm() > beforeY);
    }

    void redeployAfterStopStartsFromInitialOrbit()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        controller.stopSimulation();

        controller.deploySatellite();
        QCOMPARE(controller.totalSteps(), qulonglong(0));
        QCOMPARE(controller.satelliteXKm(), 7000.0);
        QCOMPARE(controller.satelliteYKm(), 0.0);
        QVERIFY(controller.isRunning());
        controller.stopSimulation();
    }
};

QTEST_GUILESS_MAIN(SimulationControllerTests)
#include "test_simulation_controller.moc"
