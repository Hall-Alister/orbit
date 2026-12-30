#include "app/SimulationController.h"
#include "core/ThrustPhysics.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include <cmath>

namespace {

int menuIndexOf(
    const orbit::app::SimulationController &controller,
    const QString &id)
{
    const QVariantList items = controller.stationMenuItems();
    for (int index = 0; index < items.size(); ++index) {
        if (items[index].toMap().value(QStringLiteral("id")).toString() == id) {
            return index;
        }
    }
    return -1;
}

void activateMenuItemById(
    orbit::app::SimulationController &controller,
    const QString &id)
{
    const int target = menuIndexOf(controller, id);
    QVERIFY2(target >= 0, qPrintable(QStringLiteral("menu item not found: ") + id));
    const int count = static_cast<int>(controller.stationMenuItems().size());
    for (int step = 0; step < count + 1 && controller.stationMenuIndex() != target; ++step) {
        controller.menuDown();
    }
    QCOMPARE(controller.stationMenuIndex(), target);
    controller.menuActivate();
}

QByteArray readWholeFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }
    return file.readAll();
}

bool captureNamedDebris(
    orbit::app::SimulationController &controller,
    const QString &name,
    int passes = 1)
{
    for (int pass = 0; pass < passes; ++pass) {
        QVariantMap target;
        for (const QVariant &entry : controller.debrisContacts()) {
            const QVariantMap contact = entry.toMap();
            if (contact.value(QStringLiteral("name")).toString() == name) {
                target = contact;
                break;
            }
        }
        if (target.isEmpty()
            || controller.captureSalvageAtForTest(
                   target.value(QStringLiteral("xKm")).toDouble(),
                   target.value(QStringLiteral("yKm")).toDouble()) <= 0) {
            return false;
        }
        if (passes > 1 && pass + 1 < passes) {
            if (controller.captureSalvageAtForTest(1'000'000.0, 0.0) != 0) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

class SimulationControllerTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void startsStowed()
    {
        orbit::app::SimulationController controller;
        QCOMPARE(controller.state(), QStringLiteral("STOWED"));
        QCOMPARE(controller.steeringIntent(), QStringLiteral("NEUTRAL"));
        QVERIFY(!controller.isRunning());
        QVERIFY(!controller.isPaused());
        QVERIFY(!controller.isDeployed());
        QCOMPARE(controller.totalSteps(), qulonglong(0));
        QCOMPARE(controller.coastTimeScale(), 120.0);
        QCOMPARE(controller.thrustState(), QStringLiteral("STOWED"));
        QVERIFY(!controller.isManualBurnActive());
        QVERIFY(!controller.isManualFuelExhausted());
        QVERIFY(!controller.flightComputerMessage().isEmpty());
        QVERIFY(!controller.currentOrbitPathKm().isEmpty());
        QVERIFY(controller.flightTrailKm().isEmpty());
        QCOMPARE(controller.captureRadiusKm(), 400.0);
        QCOMPARE(controller.cargoCapacityKg(), 20.0);
        QCOMPARE(controller.cargoMassKg(), 0.0);
        QCOMPARE(controller.cargoRemainingKg(), 20.0);
        QVERIFY(std::abs(controller.totalSatelliteMassKg() - 110.0) < 1e-12);
        QCOMPARE(controller.debrisContacts().size(), 9);
        QVERIFY(!controller.nearestDebrisName().isEmpty());
        QVERIFY(!controller.nearestDebrisDetail().isEmpty());
        QVERIFY(controller.cargoMaterialEntries().isEmpty());
        QVERIFY(controller.cargoComponentEntries().isEmpty());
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

    void toggleSimulationHandlesDeployPauseResume()
    {
        orbit::app::SimulationController controller;
        controller.toggleSimulation();
        QCOMPARE(controller.state(), QStringLiteral("RUNNING"));
        QVERIFY(controller.isDeployed());

        controller.toggleSimulation();
        QCOMPARE(controller.state(), QStringLiteral("PAUSED"));

        controller.toggleSimulation();
        QCOMPARE(controller.state(), QStringLiteral("RUNNING"));
        controller.stopSimulation();
        QCOMPARE(controller.state(), QStringLiteral("STOWED"));
    }

    void capturesInitialSalvageAndTracksCargoMass()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.cargoMassKg() > 0.0, 8000);
        QVERIFY(std::abs(controller.cargoMassKg() - 3.5) < 1e-9);
        QCOMPARE(controller.cargoMaterialEntries().size(), 2);
        QVERIFY(controller.cargoComponentEntries().isEmpty());
        QCOMPARE(controller.debrisContacts().size(), 8);
        QVERIFY(std::abs(
                    controller.cargoRemainingKg()
                    - (controller.cargoCapacityKg() - controller.cargoMassKg()))
                < 1e-9);
        QVERIFY(std::abs(
                    controller.totalSatelliteMassKg()
                    - (100.0 + controller.cargoMassKg()
                       + controller.propellantMassKg()))
                < 1e-9);
        QVERIFY(controller.totalSatelliteMassKg() > 113.0);
        QVERIFY(controller.flightComputerMessage().contains(
            QStringLiteral("SALVAGE")));
        QVERIFY(controller.nearestDebrisName() != QStringLiteral("Solar Panel Shard"));

        const QVariantList before = controller.debrisContacts();
        QVERIFY(before.size() == 8);
        const double beforeX = before[0].toMap().value(QStringLiteral("xKm")).toDouble();
        const double beforeY = before[0].toMap().value(QStringLiteral("yKm")).toDouble();
        QTest::qWait(150);
        const QVariantList after = controller.debrisContacts();
        QVERIFY(after.size() == 8);
        const double afterX = after[0].toMap().value(QStringLiteral("xKm")).toDouble();
        const double afterY = after[0].toMap().value(QStringLiteral("yKm")).toDouble();
        QVERIFY(beforeX != afterX || beforeY != afterY);

        controller.stopSimulation();
        QCOMPARE(controller.cargoMassKg(), 0.0);
        QVERIFY(controller.cargoMaterialEntries().isEmpty());
        QVERIFY(controller.cargoComponentEntries().isEmpty());
        QCOMPARE(controller.debrisContacts().size(), 9);
    }

    void cargoMassReducesManualThrustAcceleration()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.cargoMassKg() > 0.0, 8000);
        controller.setSteeringLeft();
        QTRY_VERIFY_WITH_TIMEOUT(
            std::hypot(controller.thrustAccelerationXKmPerSecondSquared(),
                       controller.thrustAccelerationYKmPerSecondSquared()) > 0.0,
            1000);
        const double magnitude = std::hypot(
            controller.thrustAccelerationXKmPerSecondSquared(),
            controller.thrustAccelerationYKmPerSecondSquared());
        const double totalMassKg = controller.totalSatelliteMassKg();
        const auto expected =
            orbit::core::calculateThrustAccelerationMagnitudeKmPerSecondSquared(
                100.0, totalMassKg);
        const auto cargoFree =
            orbit::core::calculateThrustAccelerationMagnitudeKmPerSecondSquared(
                100.0, 110.0);
        QVERIFY(expected.has_value() && cargoFree.has_value());
        QVERIFY(std::abs(magnitude - *expected) < 1e-6);
        QVERIFY(magnitude < *cargoFree);
        QVERIFY(totalMassKg > 113.0);
        controller.stopSimulation();
    }

    void manualThrustConsumesFuelAndChangesOrbit()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);

        const double initialFuel = controller.propellantMassKg();
        controller.setSteeringLeft();
        QCOMPARE(controller.steeringIntent(), QStringLiteral("LEFT"));
        QVERIFY(controller.isManualBurnActive());
        QCOMPARE(controller.thrustState(), QStringLiteral("MANUAL BURN / LEFT"));

        QTRY_VERIFY_WITH_TIMEOUT(controller.propellantMassKg() < initialFuel, 1500);
        QTRY_VERIFY_WITH_TIMEOUT(controller.eccentricity() > 1e-5, 1500);
        const double thrustX = controller.thrustAccelerationXKmPerSecondSquared();
        const double thrustY = controller.thrustAccelerationYKmPerSecondSquared();
        QVERIFY(std::hypot(thrustX, thrustY) > 0.0);

        controller.clearSteering();
        QCOMPARE(controller.steeringIntent(), QStringLiteral("NEUTRAL"));
        QVERIFY(!controller.isManualBurnActive());
        QTRY_VERIFY_WITH_TIMEOUT(
            std::hypot(controller.thrustAccelerationXKmPerSecondSquared(),
                       controller.thrustAccelerationYKmPerSecondSquared()) < 1e-12,
            1000);
        const double coastFuel = controller.propellantMassKg();
        QTest::qWait(50);
        QVERIFY(std::abs(controller.propellantMassKg() - coastFuel) < 1e-12);
        QCOMPARE(controller.thrustState(), QStringLiteral("COASTING"));
        controller.stopSimulation();
    }

    void manualSteeringIsLockedDuringTransfer()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        controller.commitSelectedTransfer();
        QVERIFY(controller.isTransferActive());
        QVERIFY(!controller.isManualBurnActive());

        controller.setSteeringRight();
        QCOMPARE(controller.steeringIntent(), QStringLiteral("NEUTRAL"));
        QTRY_VERIFY_WITH_TIMEOUT(controller.transferProgress() > 0.0, 2000);
        controller.cancelTransfer();
        controller.setSteeringRight();
        QCOMPARE(controller.steeringIntent(), QStringLiteral("RIGHT"));
        QVERIFY(controller.isManualBurnActive());
        controller.stopSimulation();
    }

    void exposesOrbitPreviewTrailAndFlightComputerStatus()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QVERIFY(controller.currentOrbitPathKm().size() >= 3);
        QVERIFY(controller.selectedTransferArcKm().size() >= 2);
        QVERIFY(controller.selectedTransferOrbitKm().size() >= 3);
        QVERIFY(controller.otherTransferArcKm().size() >= 2);
        QVERIFY(controller.otherTransferOrbitKm().size() >= 3);
        QVERIFY(controller.hasSelectedTransferPreview());
        QVERIFY(controller.selectedTransferPostEccentricity() > 0.0);
        QVERIFY(controller.selectedTransferPostPeriapsisKm() > 0.0);
        QVERIFY(controller.hasSelectedTransferPostApoapsis());
        QVERIFY(controller.selectedTransferPostApoapsisKm()
                > controller.selectedTransferPostPeriapsisKm());

        QTRY_VERIFY_WITH_TIMEOUT(controller.flightTrailKm().size() > 1, 1500);
        const QString deployedMessage = controller.flightComputerMessage();
        controller.pauseSimulation();
        QVERIFY(controller.flightComputerMessage() != deployedMessage);
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("PAUSED")));
        controller.stopSimulation();
        QVERIFY(controller.flightTrailKm().isEmpty());
        QVERIFY(!controller.currentOrbitPathKm().isEmpty());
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

    void stationMenuSupportsSparePduSaveBackupLoadAndNewRun()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openStationMenu();
        QVERIFY(controller.isDocked());
        QCOMPARE(controller.state(), QStringLiteral("DOCKED"));
        QCOMPARE(controller.stationScreen(), QStringLiteral("root"));
        QVERIFY(controller.stationMenuItems().size() >= 6);

        // First save: no backup yet.
        activateMenuItemById(controller, QStringLiteral("save"));
        QVERIFY(QFile::exists(saveDir.filePath(QStringLiteral("campaign.save"))));
        QVERIFY(!QFile::exists(saveDir.filePath(QStringLiteral("campaign.backup"))));

        activateMenuItemById(controller, QStringLiteral("shop"));
        QCOMPARE(controller.stationScreen(), QStringLiteral("shop"));

        // Build a spare PDU from starter stock (4 kg ordinary + 1 kg electronics).
        activateMenuItemById(controller, QStringLiteral("buildPdu"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SPARE PDU BUILT")));

        // The starter satellite already has its fixed PDU, so replacement install
        // is not offered until a PDU is missing.
        QCOMPARE(menuIndexOf(controller, QStringLiteral("installPdu")), -1);

        // Build a second satellite with a standard metal frame (30 kg ordinary metal).
        activateMenuItemById(controller, QStringLiteral("build:standard"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("FRAME BUILT")));
        const int standardIndex = menuIndexOf(controller, QStringLiteral("build:standard"));
        QVERIFY(standardIndex >= 0);
        QVERIFY(controller.stationMenuItems()[standardIndex]
                    .toMap().value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("HAVE 26.0 KG")));

        // Second save: the previous save becomes the single backup snapshot.
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("save"));
        const QString savePath = saveDir.filePath(QStringLiteral("campaign.save"));
        const QString backupPath = saveDir.filePath(QStringLiteral("campaign.backup"));
        QVERIFY(QFile::exists(backupPath));
        const QByteArray backup = readWholeFile(backupPath);
        const QByteArray save = readWholeFile(savePath);
        QVERIFY(!backup.isEmpty());
        QVERIFY(!save.isEmpty());
        QVERIFY(backup != save);

        // A fresh controller loads the saved campaign and sees the built satellite.
        orbit::app::SimulationController loaded;
        loaded.loadSavedCampaign();
        loaded.openStationMenu();
        activateMenuItemById(loaded, QStringLiteral("hangar"));
        QCOMPARE(loaded.stationScreen(), QStringLiteral("hangar"));
        QVERIFY(menuIndexOf(loaded, QStringLiteral("select:1")) >= 0);

        // New Run is a factory reset and needs confirmation.
        loaded.menuBack();
        activateMenuItemById(loaded, QStringLiteral("newRun"));
        QCOMPARE(loaded.stationScreen(), QStringLiteral("confirmNewRun"));
        activateMenuItemById(loaded, QStringLiteral("confirmNewRun"));
        QVERIFY(!loaded.isDocked());
        QCOMPARE(loaded.state(), QStringLiteral("STOWED"));
        QVERIFY(QFile::exists(savePath));

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void launchFromStationStartsFlightAndEmergencyRepairIsSafe()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openStationMenu();
        activateMenuItemById(controller, QStringLiteral("launch"));
        QCOMPARE(controller.stationScreen(), QStringLiteral("launch"));
        QVERIFY(menuIndexOf(controller, QStringLiteral("launchNow")) >= 0);
        activateMenuItemById(controller, QStringLiteral("launchNow"));
        QVERIFY(controller.isRunning());
        QVERIFY(!controller.isDocked());
        QCOMPARE(controller.state(), QStringLiteral("RUNNING"));

        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);
        // Nothing is damaged yet: emergency repair reports that it is unavailable.
        controller.emergencyRepair();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("EMERGENCY REPAIR")));
        // Station menu keys do nothing in flight.
        controller.menuDown();
        controller.menuActivate();
        QVERIFY(!controller.isDocked());
        QCOMPARE(controller.state(), QStringLiteral("RUNNING"));
        controller.stopSimulation();
        QCOMPARE(controller.state(), QStringLiteral("STOWED"));

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void stationMenuFitsDismantledPartsIntoNewFrame()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openStationMenu();

        // Build an empty standard-metal frame (30 kg ordinary metal) and check storage.
        activateMenuItemById(controller, QStringLiteral("shop"));
        activateMenuItemById(controller, QStringLiteral("build:standard"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("FRAME BUILT")));
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("storage"));
        QCOMPARE(controller.stationScreen(), QStringLiteral("storage"));
        QVERIFY(menuIndexOf(controller, QStringLiteral("back")) >= 0);

        // Select the starter satellite in the hangar, then dismantle it for all parts.
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("hangar"));
        activateMenuItemById(controller, QStringLiteral("select:0"));
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("shop"));
        activateMenuItemById(controller, QStringLiteral("dismantle"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SATELLITE DISMANTLED")));

        // The remaining empty frame is active. Fit every matching stored part.
        int installed = 0;
        for (int step = 0; step < 12; ++step) {
            const QVariantList items = controller.stationMenuItems();
            QString nextId;
            for (const QVariant &entry : items) {
                const QString itemId = entry.toMap().value(QStringLiteral("id")).toString();
                if (itemId.startsWith(QStringLiteral("install:"))) {
                    nextId = itemId;
                    break;
                }
            }
            if (nextId.isEmpty()) {
                break;
            }
            activateMenuItemById(controller, nextId);
            QVERIFY2(controller.flightComputerMessage().contains(QStringLiteral("PART INSTALLED")),
                     qPrintable(controller.flightComputerMessage()));
            ++installed;
        }
        QCOMPARE(installed, 8);

        // The rebuilt frame carries its own fixed PDU, so it reports ready to launch.
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("launch"));
        const int launchIndex = menuIndexOf(controller, QStringLiteral("launchNow"));
        QVERIFY(launchIndex >= 0);
        QVERIFY(controller.stationMenuItems()[launchIndex]
                    .toMap().value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("READY /")));

        // Removing an installed part returns it to storage and it can be fitted again.
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("shop"));
        activateMenuItemById(controller, QStringLiteral("removeSlot:0"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("PART REMOVED")));
        bool hasFitOption = false;
        for (const QVariant &entry : controller.stationMenuItems()) {
            if (entry.toMap().value(QStringLiteral("id")).toString()
                    .startsWith(QStringLiteral("install:0:"))) {
                hasFitOption = true;
                break;
            }
        }
        QVERIFY(hasFitOption);

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void saveWhileFlyingIsRefusedAndKeepsStationSave()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openStationMenu();
        activateMenuItemById(controller, QStringLiteral("save"));
        const QString savePath = saveDir.filePath(QStringLiteral("campaign.save"));
        const QByteArray stationSave = readWholeFile(savePath);
        QVERIFY(!stationSave.isEmpty());

        activateMenuItemById(controller, QStringLiteral("launch"));
        activateMenuItemById(controller, QStringLiteral("launchNow"));
        QVERIFY(controller.isRunning());
        QTRY_VERIFY_WITH_TIMEOUT(controller.totalSteps() > 0, 1000);

        controller.saveGame();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SAVE REFUSED")));
        QCOMPARE(readWholeFile(savePath), stationSave);
        controller.stopSimulation();
        QCOMPARE(controller.state(), QStringLiteral("STOWED"));

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void loadFallsBackToBackupWhenPrimarySaveIsDamaged()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openStationMenu();
        activateMenuItemById(controller, QStringLiteral("save"));
        activateMenuItemById(controller, QStringLiteral("shop"));
        activateMenuItemById(controller, QStringLiteral("build:standard"));
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("save"));

        // Damage the primary save. The backup holds the previous station save,
        // which has only the starter satellite.
        const QString savePath = saveDir.filePath(QStringLiteral("campaign.save"));
        QFile saveFile(savePath);
        QVERIFY(saveFile.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QCOMPARE(saveFile.write("DAMAGED SAVE\n"), qint64(13));
        saveFile.close();

        orbit::app::SimulationController loaded;
        loaded.loadSavedCampaign();
        QVERIFY(loaded.flightComputerMessage().contains(QStringLiteral("LOADED FROM BACKUP")));
        loaded.openStationMenu();
        activateMenuItemById(loaded, QStringLiteral("hangar"));
        QVERIFY(menuIndexOf(loaded, QStringLiteral("select:1")) < 0);
        QVERIFY(menuIndexOf(loaded, QStringLiteral("select:0")) >= 0);

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void loadWithNoValidSaveStartsNewCampaign()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.loadSavedCampaign();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("NO VALID SAVE FOUND")));
        QVERIFY(!QFile::exists(saveDir.filePath(QStringLiteral("campaign.save"))));
        QVERIFY(controller.stationMenuItems().isEmpty() || !controller.isDocked());

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void settingsIsTopBarPlaceholderAndRootMenuOrderMatchesDesign()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openSettings();
        QVERIFY(controller.isDocked());
        QCOMPARE(controller.stationScreen(), QStringLiteral("settings"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("PLACEHOLDER")));
        controller.menuBack();
        QCOMPARE(controller.stationScreen(), QStringLiteral("root"));

        // D-123 confirmed order: Hangar, Construction shop, Achievements,
        // Easter eggs, Launch. The remaining station options follow, and
        // Settings is not a main-menu entry.
        QStringList ids;
        for (const QVariant &entry : controller.stationMenuItems()) {
            ids.append(entry.toMap().value(QStringLiteral("id")).toString());
        }
        QCOMPARE(ids,
                 (QStringList{QStringLiteral("hangar"),
                              QStringLiteral("shop"),
                              QStringLiteral("achievements"),
                              QStringLiteral("easterEggs"),
                              QStringLiteral("launch"),
                              QStringLiteral("storage"),
                              QStringLiteral("save"),
                              QStringLiteral("newRun"),
                              QStringLiteral("quit")}));
        controller.menuBack();
        QVERIFY(!controller.isDocked());

        // Settings from the top bar is refused during an active expedition.
        controller.openStationMenu();
        activateMenuItemById(controller, QStringLiteral("launch"));
        activateMenuItemById(controller, QStringLiteral("launchNow"));
        QVERIFY(controller.isRunning());
        controller.openSettings();
        QCOMPARE(controller.state(), QStringLiteral("RUNNING"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SETTINGS")));
        controller.stopSimulation();

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void automaticDockingOpensCargoTransferPanelAndSaves()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.deploySatellite();
        QVERIFY(controller.isRunning());
        // Prototype coast rate is 120x, so the first docking pass is about
        // 5,000 simulated seconds (about 42 real seconds).
        QTRY_VERIFY_WITH_TIMEOUT(controller.isDocked(), 90000);
        QCOMPARE(controller.state(), QStringLiteral("DOCKED"));
        QCOMPARE(controller.stationScreen(), QStringLiteral("storage"));
        QVERIFY(controller.stationHeader().contains(QStringLiteral("BASE STORAGE")));
        QVERIFY(QFile::exists(saveDir.filePath(QStringLiteral("campaign.save"))));

        controller.menuBack();
        QCOMPARE(controller.stationScreen(), QStringLiteral("root"));

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void collisionWearDamagesFrameOncePerContact()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        controller.pauseSimulation();
        QCOMPARE(controller.frameConditionPercent(), 100.0);
        QSignalSpy campaignChanged(
            &controller, &orbit::app::SimulationController::campaignChanged);

        const double slotBefore = controller.slotConditionForTest(0);
        const double pduBefore = controller.pduConditionForTest();
        const std::uint64_t id = controller.addCollisionContactForTest(
            QStringLiteral("TEST SHARD"), 2.0, 0.0);
        QVERIFY(id > 0);
        // D-129: the frame takes 75% of the hit and the installed parts share
        // 25% equally (eight slot parts plus the fixed PDU).
        const orbit::core::CollisionDamageSplit split =
            orbit::core::collisionDamageSplit(
                2.0, orbit::core::FrameVariant::StandardMetal);
        const double expectedLoss = split.frameLoss * 100.0;
        QVERIFY(std::abs(controller.frameConditionPercent()
                         - (100.0 - expectedLoss)) < 1e-6);
        const double expectedPartLoss = split.installedPartsTotal / 9.0;
        QVERIFY(std::abs(controller.slotConditionForTest(0)
                         - (slotBefore - expectedPartLoss)) < 1e-9);
        QVERIFY(std::abs(controller.pduConditionForTest()
                         - (pduBefore - expectedPartLoss)) < 1e-9);
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("IMPACT")));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("TEST SHARD")));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("INSTALLED PART")));
        QVERIFY(campaignChanged.count() >= 1);

        // The same contact stays latched while it is near, so wear applies once.
        const double slotAfterFirst = controller.slotConditionForTest(0);
        controller.runCollisionCheckForTest();
        QVERIFY(std::abs(controller.frameConditionPercent()
                         - (100.0 - expectedLoss)) < 1e-6);
        QVERIFY(std::abs(controller.slotConditionForTest(0) - slotAfterFirst) < 1e-12);
        controller.stopSimulation();
    }

    void destroyedFrameTransitionsToLostSatellite()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.deploySatellite();
        controller.pauseSimulation();
        QSignalSpy stateChanged(
            &controller, &orbit::app::SimulationController::stateChanged);

        const std::uint64_t id = controller.addCollisionContactForTest(
            QStringLiteral("TEST WRECK"), 100.0, 0.0);
        QVERIFY(id > 0);
        QVERIFY(controller.isDocked());
        QCOMPARE(controller.state(), QStringLiteral("DOCKED"));
        QCOMPARE(controller.stationScreen(), QStringLiteral("root"));
        QCOMPARE(controller.frameConditionPercent(), 0.0);
        QVERIFY(stateChanged.count() >= 1);
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SIGNAL LOST")));

        // The lost satellite is saved as debris and leaves the hangar empty.
        const QString savePath = saveDir.filePath(QStringLiteral("campaign.save"));
        QVERIFY(QFile::exists(savePath));
        QVERIFY(readWholeFile(savePath).contains("LOSSSAT"));
        const int hangarIndex = menuIndexOf(controller, QStringLiteral("hangar"));
        QVERIFY(hangarIndex >= 0);
        QVERIFY(controller.stationMenuItems()[hangarIndex]
                    .toMap().value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("0 SATELLITE")));

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void prototypeExpeditionLoopCanRebuildAfterSatelliteLoss()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openStationMenu();
        activateMenuItemById(controller, QStringLiteral("launch"));
        activateMenuItemById(controller, QStringLiteral("launchNow"));
        QVERIFY(controller.isRunning());
        controller.pauseSimulation();

        // Preserve the simple onboarding shard when it is still in the field,
        // then capture the CPU/solar crossing. Docking uses the real
        // unload/save/menu path.
        bool panelShardAvailable = false;
        for (const QVariant &entry : controller.debrisContacts()) {
            if (entry.toMap().value(QStringLiteral("name")).toString()
                == QStringLiteral("Solar Panel Shard")) {
                panelShardAvailable = true;
                break;
            }
        }
        if (panelShardAvailable) {
            QVERIFY(captureNamedDebris(controller, QStringLiteral("Solar Panel Shard")));
        }
        (void)captureNamedDebris(controller, QStringLiteral("Avionics Module"));
        bool hasCpu = false;
        for (const QVariant &entry : controller.cargoComponentEntries()) {
            if (entry.toMap().value(QStringLiteral("family")).toString()
                == QStringLiteral("CPU")) {
                hasCpu = true;
            }
        }
        QVERIFY(hasCpu);
        QVERIFY(controller.cargoMassKg() <= controller.cargoCapacityKg());
        QVERIFY(controller.cargoMassKg() >= 5.0);
        controller.dockAtStationForTest();
        QVERIFY(controller.isDocked());
        QCOMPARE(controller.stationScreen(), QStringLiteral("storage"));
        QCOMPARE(controller.cargoMassKg(), 0.0);
        QVERIFY(QFile::exists(saveDir.filePath(QStringLiteral("campaign.save"))));

        // Unloaded goods and starter stock support station reinvestment.
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("shop"));
        controller.setFrameConditionForTest(0.8);
        activateMenuItemById(controller, QStringLiteral("repairTarget:frame"));
        activateMenuItemById(controller, QStringLiteral("doRepair:small"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("REPAIR COMPLETE")));
        QVERIFY(std::abs(controller.frameConditionPercent() - 100.0) < 1e-9);
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("buildPdu"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SPARE PDU BUILT")));

        // Collect remaining component families across cargo-limited sorties.
        // The deterministic field is reset on docking, so each sortie selects
        // a different useful subset from the same provisional scenario.
        const auto flyCaptureAndDock = [&controller](
            std::initializer_list<std::pair<QString, int>> targets) {
            controller.launchExpedition();
            QVERIFY(controller.isRunning());
            controller.pauseSimulation();
            for (const auto &target : targets) {
                QVERIFY(captureNamedDebris(
                    controller, target.first, target.second));
            }
            QVERIFY(controller.cargoMassKg() <= controller.cargoCapacityKg());
            controller.dockAtStationForTest();
            QVERIFY(controller.isDocked());
            QCOMPARE(controller.cargoMassKg(), 0.0);
        };
        flyCaptureAndDock({{QStringLiteral("Thruster Assembly"), 1}});
        flyCaptureAndDock({
            {QStringLiteral("Fuel Tank Section"), 1},
            {QStringLiteral("Solar Panel Shard"), 1},
        });
        flyCaptureAndDock({
            {QStringLiteral("Collection Scoop"), 1},
            {QStringLiteral("Cable Harness"), 1},
            {QStringLiteral("Insulation Blanket"), 1},
            {QStringLiteral("Solar Panel Shard"), 1},
        });
        flyCaptureAndDock({{QStringLiteral("Solar Truss Wreck"), 3}});
        flyCaptureAndDock({{QStringLiteral("Battery Cask Wreck"), 3}});

        // Loss is reached through the existing collision/flight failure path.
        controller.launchExpedition();
        QVERIFY(controller.isRunning());
        controller.pauseSimulation();
        QVERIFY(controller.addCollisionContactForTest(
                    QStringLiteral("TEST LOSS WRECK"), 100.0, 0.0) > 0);
        QVERIFY(controller.isDocked());
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SIGNAL LOST")));
        QVERIFY(readWholeFile(saveDir.filePath(QStringLiteral("campaign.save")))
                    .contains("LOSSSAT"));

        // The recovered families plus the New Run stock can build and fit a
        // replacement. The empty frame supplies its fixed PDU fitting.
        activateMenuItemById(controller, QStringLiteral("shop"));
        activateMenuItemById(controller, QStringLiteral("build:standard"));
        int installed = 0;
        for (int step = 0; step < 16; ++step) {
            QString installId;
            for (const QVariant &entry : controller.stationMenuItems()) {
                const QString id = entry.toMap().value(QStringLiteral("id")).toString();
                if (id.startsWith(QStringLiteral("install:"))) {
                    installId = id;
                    break;
                }
            }
            if (installId.isEmpty()) {
                break;
            }
            activateMenuItemById(controller, installId);
            ++installed;
        }
        QCOMPARE(installed, 8);
        activateMenuItemById(controller, QStringLiteral("back"));
        activateMenuItemById(controller, QStringLiteral("launch"));
        const int launchNowIndex = menuIndexOf(controller, QStringLiteral("launchNow"));
        QVERIFY(launchNowIndex >= 0);
        QVERIFY(controller.stationMenuItems()[launchNowIndex]
                    .toMap().value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("READY /")));
        activateMenuItemById(controller, QStringLiteral("launchNow"));
        QVERIFY(controller.isRunning());
        controller.pauseSimulation();
        controller.dockAtStationForTest();
        QVERIFY(controller.isDocked());

        // Docking saved the replacement campaign; a fresh controller restores
        // a launch-ready satellite and the prior loss record.
        const QByteArray savedCampaign = readWholeFile(
            saveDir.filePath(QStringLiteral("campaign.save")));
        QVERIFY(savedCampaign.contains("LOSSSAT"));
        orbit::app::SimulationController loaded;
        loaded.loadSavedCampaign();
        loaded.openStationMenu();
        activateMenuItemById(loaded, QStringLiteral("launch"));
        const int loadedLaunchNow = menuIndexOf(loaded, QStringLiteral("launchNow"));
        QVERIFY(loadedLaunchNow >= 0);
        QVERIFY(loaded.stationMenuItems()[loadedLaunchNow]
                    .toMap().value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("READY /")));

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void basePowerDrainsWithSimulatedTimeAndWarns()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        controller.pauseSimulation();
        QCOMPARE(controller.basePowerFraction(), 1.0);
        QVERIFY(controller.basePowerText().contains(QStringLiteral("100%")));
        QSignalSpy powerChanged(
            &controller, &orbit::app::SimulationController::basePowerChanged);

        controller.advanceBasePowerForTest(3600.0);
        QVERIFY(std::abs(controller.basePowerFraction() - 0.99) < 1e-9);
        QVERIFY(!controller.basePowerWarning());
        QVERIFY(controller.basePowerText().contains(QStringLiteral("99%")));
        QVERIFY(powerChanged.count() >= 1);

        // The provisional warning threshold is 25% of the charge.
        controller.advanceBasePowerForTest(3600.0 * 75.0);
        QVERIFY(controller.basePowerWarning());
        QVERIFY(controller.basePowerText().contains(QStringLiteral("LOW")));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("BASE POWER LOW")));

        // Long time clamps at zero and never causes failure.
        controller.advanceBasePowerForTest(3600.0 * 1000.0);
        QCOMPARE(controller.basePowerFraction(), 0.0);
        QVERIFY(controller.basePowerText().contains(QStringLiteral("0%")));
        QVERIFY(controller.basePowerText().contains(QStringLiteral("NO FAILURE")));
        QVERIFY(!controller.isDocked());
        controller.stopSimulation();
    }

    void conditionWarningsUseEightyFiftyThirtyThresholds()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        controller.pauseSimulation();

        controller.setFrameConditionForTest(0.80);
        controller.setPartConditionsForTest(0.79, 0.79);
        controller.evaluateFlightChecksForTest();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("CONDITION WARNING")));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("BELOW 80%")));

        // No new threshold crossing: no new warning replaces the message.
        controller.emergencyRepair();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("EMERGENCY REPAIR")));
        controller.evaluateFlightChecksForTest();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("EMERGENCY REPAIR")));

        controller.setFrameConditionForTest(0.50);
        controller.setPartConditionsForTest(0.49, 0.49);
        controller.evaluateFlightChecksForTest();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("CONDITION WARNING")));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("BELOW 50%")));

        controller.setFrameConditionForTest(0.30);
        controller.setPartConditionsForTest(0.29, 0.29);
        controller.evaluateFlightChecksForTest();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("CONDITION WARNING")));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("BELOW 30%")));

        // Raising the condition resets the bands, so a later drop warns again.
        controller.setFrameConditionForTest(0.85);
        controller.setPartConditionsForTest(0.85, 0.85);
        controller.evaluateFlightChecksForTest();
        controller.setPartConditionsForTest(0.49, 0.49);
        controller.evaluateFlightChecksForTest();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("CONDITION WARNING")));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("BELOW 50%")));
        controller.stopSimulation();
    }

    void componentConditionEntriesExposeStableLiveCampaignState()
    {
        orbit::app::SimulationController controller;
        QSignalSpy campaignChanged(
            &controller, &orbit::app::SimulationController::campaignChanged);

        QVariantList entries = controller.componentConditionEntries();
        QCOMPARE(entries.size(), 10); // Frame, eight slots, and fixed PDU.
        QCOMPARE(entries.first().toMap().value(QStringLiteral("partName")).toString(),
                 QStringLiteral("FRAME"));
        QCOMPARE(entries.last().toMap().value(QStringLiteral("partName")).toString(),
                 QStringLiteral("PDU"));
        QCOMPARE(entries[1].toMap().value(QStringLiteral("slotLabel")).toString(),
                 QStringLiteral("SLOT 1"));
        QCOMPARE(entries[1].toMap().value(QStringLiteral("partName")).toString(),
                 QStringLiteral("THRUSTER 1"));
        QCOMPARE(entries[1].toMap().value(QStringLiteral("conditionPercent")).toDouble(),
                 100.0);
        QCOMPARE(entries[1].toMap().value(QStringLiteral("status")).toString(),
                 QStringLiteral("OPERATIONAL"));

        controller.setFrameConditionForTest(0.50);
        controller.setPartConditionsForTest(0.30, 0.0);
        entries = controller.componentConditionEntries();
        QCOMPARE(campaignChanged.count(), 2);
        QCOMPARE(entries[0].toMap().value(QStringLiteral("conditionPercent")).toDouble(),
                 50.0);
        QCOMPARE(entries[0].toMap().value(QStringLiteral("status")).toString(),
                 QStringLiteral("SEVERELY DAMAGED"));
        QCOMPARE(entries[1].toMap().value(QStringLiteral("conditionPercent")).toDouble(),
                 30.0);
        QCOMPARE(entries[1].toMap().value(QStringLiteral("status")).toString(),
                 QStringLiteral("CRITICAL"));
        QVERIFY(entries.last().toMap().value(QStringLiteral("destroyed")).toBool());
        QCOMPARE(entries.last().toMap().value(QStringLiteral("status")).toString(),
                 QStringLiteral("DESTROYED"));

        // A station repair changes the same authoritative values read by this
        // property and emits the property notifier used by QML bindings.
        controller.setPartConditionsForTest(0.40, 0.50);
        controller.openStationMenu();
        activateMenuItemById(controller, QStringLiteral("shop"));
        activateMenuItemById(controller, QStringLiteral("repairTarget:slot:0"));
        activateMenuItemById(controller, QStringLiteral("doRepair:small"));
        entries = controller.componentConditionEntries();
        QCOMPARE(entries[1].toMap().value(QStringLiteral("conditionPercent")).toDouble(),
                 60.0);
        QCOMPARE(entries[1].toMap().value(QStringLiteral("status")).toString(),
                 QStringLiteral("DAMAGED"));
        QVERIFY(campaignChanged.count() >= 4);
    }

    void lostSatelliteVisibilityRecoveryAndSaveRoundTrip()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.addLostSatelliteRecordForTest(QStringLiteral("JANITOR-A"), 7000.0, 0.0);
        controller.addLostSatelliteRecordForTest(QStringLiteral("JANITOR-B"), 0.0, 7100.0);
        QVariantList lost = controller.lostSatelliteEntries();
        QCOMPARE(lost.size(), 2);
        QCOMPARE(lost[0].toMap().value(QStringLiteral("name")).toString(),
                 QStringLiteral("JANITOR-A"));
        QCOMPARE(lost[0].toMap().value(QStringLiteral("lastKnownRadiusKm")).toDouble(),
                 7000.0);
        QCOMPARE(lost[0].toMap().value(QStringLiteral("recoverablePieceCount")).toULongLong(),
                 qulonglong(1));

        controller.openStationMenu();
        const int hangar = menuIndexOf(controller, QStringLiteral("hangar"));
        QVERIFY(hangar >= 0);
        QVERIFY(controller.stationMenuItems()[hangar].toMap()
                    .value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("2 LOST RECORD")));
        activateMenuItemById(controller, QStringLiteral("hangar"));
        bool sawOrbitAndRecoveryHint = false;
        for (const QVariant &item : controller.stationMenuItems()) {
            const QVariantMap row = item.toMap();
            if (row.value(QStringLiteral("label")).toString()
                    .contains(QStringLiteral("JANITOR-A"))) {
                const QString detail = row.value(QStringLiteral("detail")).toString();
                sawOrbitAndRecoveryHint = detail.contains(QStringLiteral("LAST ORBIT 7000.0 KM"))
                    && detail.contains(QStringLiteral("ORDINARY SALVAGE PASSES"));
            }
        }
        QVERIFY(sawOrbitAndRecoveryHint);

        // The saved station state keeps both records, including their recorded
        // orbit data, across a controller reload.
        orbit::app::SimulationController loaded;
        loaded.loadSavedCampaign();
        QCOMPARE(loaded.lostSatelliteEntries().size(), 2);

        controller.deploySatellite();
        QVERIFY(controller.flightComputerMessage().contains(
            QStringLiteral("LOST SATELLITE DEBRIS TRACKED: 2 RECORD")));
        const QString firstId = lost[0].toMap()
            .value(QStringLiteral("originalId")).toString();
        const QVariantList firstDebris = controller.lostDebrisIdsForTest(firstId);
        QCOMPARE(firstDebris.size(), 2);
        QVERIFY(controller.captureLostDebrisForTest(
            firstDebris[0].toULongLong()));
        QVERIFY2(controller.flightComputerMessage().contains(
            QStringLiteral("LOST SATELLITE PART RECOVERED")),
            qPrintable(controller.flightComputerMessage()));
        QCOMPARE(controller.lostSatelliteEntries().size(), 2);

        QVERIFY(controller.captureLostDebrisForTest(
            firstDebris[1].toULongLong()));
        lost = controller.lostSatelliteEntries();
        QCOMPARE(lost.size(), 1);
        QCOMPARE(lost[0].toMap().value(QStringLiteral("name")).toString(),
                 QStringLiteral("JANITOR-B"));

        controller.dockAtStationForTest();
        orbit::app::SimulationController afterRecoverySave;
        afterRecoverySave.loadSavedCampaign();
        QCOMPARE(afterRecoverySave.lostSatelliteEntries().size(), 1);
        QCOMPARE(afterRecoverySave.lostSatelliteEntries()[0].toMap()
                     .value(QStringLiteral("name")).toString(),
                 QStringLiteral("JANITOR-B"));
        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void allInstalledPartsBelowTenPercentLosesFlyingSatellite()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.deploySatellite();
        controller.pauseSimulation();

        // Parts at exactly 10% are not below 10%: the satellite stays flying.
        controller.setPartConditionsForTest(0.10, 0.10);
        controller.evaluateFlightChecksForTest();
        QCOMPARE(controller.state(), QStringLiteral("PAUSED"));
        QVERIFY(!controller.isDocked());

        // All eight slot parts and the PDU below 10% lose the satellite.
        controller.setPartConditionsForTest(0.09, 0.09);
        controller.evaluateFlightChecksForTest();
        QVERIFY(controller.isDocked());
        QCOMPARE(controller.state(), QStringLiteral("DOCKED"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SIGNAL LOST")));
        const int hangarIndex = menuIndexOf(controller, QStringLiteral("hangar"));
        QVERIFY(hangarIndex >= 0);
        QVERIFY(controller.stationMenuItems()[hangarIndex]
                    .toMap().value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("0 SATELLITE")));
        QVERIFY(readWholeFile(saveDir.filePath(QStringLiteral("campaign.save")))
                    .contains("LOSSSAT"));
        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void launchWithAllPartsBelowTenPercentIsLostInFlight()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openStationMenu();
        // D-130: launch is not refused; the satellite is lost in flight when
        // the all-components check runs.
        controller.setPartConditionsForTest(0.05, 0.05);
        activateMenuItemById(controller, QStringLiteral("launch"));
        activateMenuItemById(controller, QStringLiteral("launchNow"));
        QVERIFY(controller.isDocked());
        QCOMPARE(controller.state(), QStringLiteral("DOCKED"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SIGNAL LOST")));
        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void emergencyRepairSkipsFixedPdu()
    {
        orbit::app::SimulationController controller;
        controller.deploySatellite();
        controller.pauseSimulation();
        // D-131: the fixed PDU is station-repair only.
        controller.setPartConditionsForTest(1.0, 0.50);
        controller.emergencyRepair();
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("NOTHING DAMAGED")));
        QVERIFY(std::abs(controller.pduConditionForTest() - 0.50) < 1e-12);
        controller.stopSimulation();
    }

    void quitDuringFlightMarksSatelliteLostAndResumesAtStation()
    {
        QTemporaryDir saveDir;
        QVERIFY(saveDir.isValid());
        qputenv("ORBIT_JANITOR_SAVE_DIR", saveDir.path().toUtf8());

        orbit::app::SimulationController controller;
        controller.openStationMenu();
        controller.prepareQuitForTest();
        // Quitting from the station does not lose the satellite.
        const int stationHangar = menuIndexOf(controller, QStringLiteral("hangar"));
        QVERIFY(stationHangar >= 0);
        QVERIFY(!controller.stationMenuItems()[stationHangar]
                     .toMap().value(QStringLiteral("detail")).toString()
                     .contains(QStringLiteral("0 SATELLITE")));

        activateMenuItemById(controller, QStringLiteral("launch"));
        activateMenuItemById(controller, QStringLiteral("launchNow"));
        QVERIFY(controller.isRunning());
        controller.pauseSimulation();
        controller.prepareQuitForTest();

        // Quitting during flight marks the active satellite as lost debris and
        // saves that before exit (D-132).
        QCOMPARE(controller.state(), QStringLiteral("DOCKED"));
        QVERIFY(controller.flightComputerMessage().contains(QStringLiteral("SIGNAL LOST")));
        const int flightHangar = menuIndexOf(controller, QStringLiteral("hangar"));
        QVERIFY(flightHangar >= 0);
        QVERIFY(controller.stationMenuItems()[flightHangar]
                    .toMap().value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("0 SATELLITE")));
        const QString savePath = saveDir.filePath(QStringLiteral("campaign.save"));
        QVERIFY(readWholeFile(savePath).contains("LOSSSAT"));

        // A fresh controller loads the station without the lost satellite.
        orbit::app::SimulationController reloaded;
        reloaded.loadSavedCampaign();
        QVERIFY(reloaded.flightComputerMessage().contains(QStringLiteral("CAMPAIGN LOADED")));
        reloaded.openStationMenu();
        const int loadedHangar = menuIndexOf(reloaded, QStringLiteral("hangar"));
        QVERIFY(loadedHangar >= 0);
        QVERIFY(reloaded.stationMenuItems()[loadedHangar]
                    .toMap().value(QStringLiteral("detail")).toString()
                    .contains(QStringLiteral("0 SATELLITE")));

        qunsetenv("ORBIT_JANITOR_SAVE_DIR");
    }

    void requestNewRunNeedsConfirmation()
    {
        orbit::app::SimulationController controller;
        controller.requestNewRun();
        QVERIFY(controller.isDocked());
        QCOMPARE(controller.stationScreen(), QStringLiteral("confirmNewRun"));

        controller.menuBack();
        QCOMPARE(controller.stationScreen(), QStringLiteral("root"));
        QVERIFY(controller.isDocked());

        controller.menuBack();
        QVERIFY(!controller.isDocked());
        QCOMPARE(controller.state(), QStringLiteral("STOWED"));
    }
};

QTEST_GUILESS_MAIN(SimulationControllerTests)
#include "test_simulation_controller.moc"
