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
        QCOMPARE(controller.steeringIntent(), QStringLiteral("NEUTRAL"));
        QVERIFY(!controller.isRunning());
        QVERIFY(!controller.isPaused());
        QVERIFY(!controller.isDeployed());
        QCOMPARE(controller.totalSteps(), qulonglong(0));
    }

    void translatesSteeringIntent()
    {
        orbit::app::SimulationController controller;
        QSignalSpy changed(&controller, &orbit::app::SimulationController::steeringIntentChanged);

        controller.setSteeringLeft();
        QCOMPARE(controller.steeringIntent(), QStringLiteral("LEFT"));
        QCOMPARE(changed.count(), 1);

        controller.setSteeringLeft();
        QCOMPARE(changed.count(), 1);

        controller.setSteeringRight();
        QCOMPARE(controller.steeringIntent(), QStringLiteral("RIGHT"));
        QCOMPARE(changed.count(), 2);

        controller.clearSteering();
        QCOMPARE(controller.steeringIntent(), QStringLiteral("NEUTRAL"));
        QCOMPARE(changed.count(), 3);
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

    void exposesDerivedOrbitalTelemetry()
    {
        orbit::app::SimulationController controller;
        QVERIFY(std::abs(controller.eccentricity()) < 1e-10);
        QVERIFY(std::abs(controller.periapsisDistanceKm() - 7000.0) < 1e-8);
        QVERIFY(controller.hasApoapsis());
        QVERIFY(std::abs(controller.apoapsisDistanceKm() - 7000.0) < 1e-8);
        QVERIFY(controller.hasOrbitalPeriod());
        QVERIFY(controller.orbitalPeriodSeconds() > 5000.0);
        QVERIFY(controller.orbitalPeriodSeconds() < 7000.0);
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
        controller.setSteeringRight();
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        controller.stopSimulation();

        QCOMPARE(controller.state(), QStringLiteral("STOWED"));
        QCOMPARE(controller.steeringIntent(), QStringLiteral("NEUTRAL"));
        QVERIFY(!controller.isRunning());
        QVERIFY(!controller.isPaused());
        QVERIFY(!controller.isDeployed());
        QCOMPARE(controller.totalSteps(), qulonglong(0));
        QCOMPARE(controller.simulationTimeSeconds(), 0.0);
        QCOMPARE(controller.satelliteXKm(), 7000.0);
        QCOMPARE(controller.satelliteYKm(), 0.0);
    }

    void selectsAndCommitsPrototypeTransfer()
    {
        orbit::app::SimulationController controller;
        QCOMPARE(controller.selectedTransferName(), QStringLiteral("OUTBOUND ARC"));
        QCOMPARE(controller.selectedTransferDirection(), QStringLiteral("RIGHT"));
        QCOMPARE(controller.selectedTransferSteps(), qulonglong(24000));
        QVERIFY(std::abs(controller.selectedTransferPropellantKg() - 4.0) < 1e-9);
        QVERIFY(controller.selectedTransferRealSeconds() > 5.0);
        QVERIFY(controller.selectedTransferRealSeconds() < 6.0);
        QVERIFY(controller.selectedTransferAvailable());
        QVERIFY(!controller.canCommitTransfer());
        QVERIFY(!controller.isTransferActive());
        QCOMPARE(controller.transferState(), QStringLiteral("IDLE"));
        QCOMPARE(controller.transferProgress(), 0.0);
        QVERIFY(std::abs(controller.propellantMassKg() - 10.0) < 1e-12);
        QVERIFY(std::abs(controller.propellantCapacityKg() - 20.0) < 1e-12);

        controller.selectNextTransfer();
        QCOMPARE(controller.selectedTransferName(), QStringLiteral("INBOUND ARC"));
        QCOMPARE(controller.selectedTransferDirection(), QStringLiteral("LEFT"));
        controller.selectNextTransfer();
        QCOMPARE(controller.selectedTransferName(), QStringLiteral("OUTBOUND ARC"));
        controller.selectPreviousTransfer();
        QCOMPARE(controller.selectedTransferName(), QStringLiteral("INBOUND ARC"));

        controller.commitSelectedTransfer();
        QVERIFY(!controller.canCommitTransfer());
        QVERIFY(!controller.isTransferActive());

        controller.deploySatellite();
        QCOMPARE(controller.selectedTransferName(), QStringLiteral("OUTBOUND ARC"));
        QVERIFY(controller.canCommitTransfer());
        const double beforeX = controller.satelliteXKm();
        const double beforeY = controller.satelliteYKm();

        controller.commitSelectedTransfer();
        QVERIFY(controller.isTransferActive());
        QCOMPARE(controller.transferState(), QStringLiteral("RUNNING"));
        QVERIFY(!controller.canCommitTransfer());

        controller.selectNextTransfer();
        QCOMPARE(controller.selectedTransferName(), QStringLiteral("OUTBOUND ARC"));

        QTRY_VERIFY_WITH_TIMEOUT(controller.transferProgress() > 0.0, 2000);
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        QVERIFY(controller.propellantMassKg() < 10.0);
        QVERIFY(controller.satelliteXKm() != beforeX || controller.satelliteYKm() != beforeY);

        controller.cancelTransfer();
        QCOMPARE(controller.transferState(), QStringLiteral("ABORTED"));
        QVERIFY(!controller.isTransferActive());
        const double fuelAfterCancel = controller.propellantMassKg();
        const qulonglong stepsAfterCancel = controller.totalSteps();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > stepsAfterCancel, 1000);
        QCOMPARE(controller.transferState(), QStringLiteral("ABORTED"));
        QVERIFY(std::abs(controller.propellantMassKg() - fuelAfterCancel) < 1e-12);

        controller.stopSimulation();
        QCOMPARE(controller.state(), QStringLiteral("STOWED"));
        QCOMPARE(controller.transferState(), QStringLiteral("IDLE"));
        QCOMPARE(controller.transferProgress(), 0.0);
        QCOMPARE(controller.selectedTransferName(), QStringLiteral("OUTBOUND ARC"));
        QVERIFY(std::abs(controller.propellantMassKg() - 10.0) < 1e-12);
        QVERIFY(!controller.canCommitTransfer());
    }

    void pausedTransferWaitsForResume()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        controller.pauseSimulation();

        controller.commitSelectedTransfer();
        QVERIFY(controller.isTransferActive());
        const qulonglong pausedSteps = controller.totalSteps();
        const double pausedFuel = controller.propellantMassKg();
        QTest::qWait(40);
        QCOMPARE(controller.totalSteps(), pausedSteps);
        QCOMPARE(controller.propellantMassKg(), pausedFuel);
        QCOMPARE(controller.transferProgress(), 0.0);

        controller.resumeSimulation();
        QTRY_VERIFY_WITH_TIMEOUT(controller.transferProgress() > 0.0, 2000);
        QVERIFY(controller.totalSteps() > pausedSteps);
        QVERIFY(controller.propellantMassKg() < pausedFuel);
        controller.stopSimulation();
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
