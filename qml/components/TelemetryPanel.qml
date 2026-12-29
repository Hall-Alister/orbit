import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    property SimulationController controller

    color: Theme.surface
    border.color: Theme.border
    border.width: 1
    radius: Theme.cornerRadius

    ScrollView {
        anchors.fill: parent
        anchors.margins: 16
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: parent.width
            spacing: 12

        Label {
            text: "FLIGHT TELEMETRY"
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            font.bold: true
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: "MISSION STATUS"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: controller.state
                color: controller.isRunning ? Theme.success : Theme.accent
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: "ORBITAL RADIUS"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: controller.isDeployed
                    ? controller.orbitalRadiusKm.toFixed(2) + " KM"
                    : "7,000.00 KM (STAGED)"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: "VELOCITY"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: controller.speedKmPerSecond.toFixed(4) + " KM/S"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        Label {
            text: "ORBITAL ELEMENTS"
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            font.bold: true
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label { text: "ECCENTRICITY"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 10 }
            Label { text: controller.eccentricity.toFixed(5); color: Theme.text; font.family: Theme.fontFamily; font.pixelSize: Theme.fontBody }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label { text: "PERIAPSIS / APOAPSIS"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 10 }
            Label {
                text: controller.periapsisDistanceKm.toFixed(1) + " / "
                    + (controller.hasApoapsis ? controller.apoapsisDistanceKm.toFixed(1) : "OPEN") + " KM"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label { text: "ORBITAL PERIOD"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 10 }
            Label {
                text: controller.hasOrbitalPeriod ? (controller.orbitalPeriodSeconds / 60).toFixed(2) + " MIN" : "NOT BOUND"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: "SIMULATION TIME"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: controller.simulationTimeSeconds.toFixed(2) + " S"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: "COMPLETED STEPS"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: controller.totalSteps.toString()
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        Label {
            text: "FLIGHT CONTROLS"
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }

        Button {
            Layout.fillWidth: true
            text: "DEPLOY SATELLITE"
            enabled: !controller.isDeployed
            onClicked: controller.deploySatellite()
        }

        RowLayout {
            Layout.fillWidth: true
            Button {
                Layout.fillWidth: true
                text: "PAUSE"
                enabled: controller.isRunning
                onClicked: controller.pauseSimulation()
            }
            Button {
                Layout.fillWidth: true
                text: "RESUME"
                enabled: controller.isPaused
                onClicked: controller.resumeSimulation()
            }
        }

        Button {
            Layout.fillWidth: true
            text: "ABORT / STOW"
            enabled: controller.isDeployed
            onClicked: controller.stopSimulation()
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        Label {
            text: "PROTOTYPE TRANSFER"
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            font.bold: true
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: "SELECTED PLAN"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: controller.selectedTransferName
                color: controller.selectedTransferAvailable ? Theme.accent : Theme.danger
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                font.bold: true
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: controller.selectedTransferDescription
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Button {
                Layout.fillWidth: true
                text: "PREV ["
                focusPolicy: Qt.NoFocus
                enabled: !controller.isTransferActive
                onClicked: controller.selectPreviousTransfer()
            }
            Button {
                Layout.fillWidth: true
                text: "NEXT ]"
                focusPolicy: Qt.NoFocus
                enabled: !controller.isTransferActive
                onClicked: controller.selectNextTransfer()
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: "BURN PLAN"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: controller.selectedTransferDirection + " LATERAL / "
                    + controller.selectedTransferSteps.toString() + " STEPS"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
            Label {
                text: "FUEL " + controller.selectedTransferPropellantKg.toFixed(2)
                    + " KG / " + controller.selectedTransferRealSeconds.toFixed(2) + " S"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: "TRANSFER STATE"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: controller.transferState
                color: controller.isTransferActive
                    ? Theme.warning
                    : (controller.transferState === "COMPLETED" ? Theme.success : Theme.text)
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
            ProgressBar {
                Layout.fillWidth: true
                from: 0
                to: 1
                value: controller.transferProgress
            }
            Label {
                text: (controller.transferProgress * 100).toFixed(1) + "% / "
                    + controller.propellantMassKg.toFixed(2) + " OF "
                    + controller.propellantCapacityKg.toFixed(1) + " KG PROPELLANT"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Button {
                Layout.fillWidth: true
                text: "COMMIT [ENTER]"
                focusPolicy: Qt.NoFocus
                enabled: controller.canCommitTransfer
                onClicked: controller.commitSelectedTransfer()
            }
            Button {
                Layout.fillWidth: true
                text: "ABORT [BKSP]"
                focusPolicy: Qt.NoFocus
                enabled: controller.isTransferActive
                onClicked: controller.cancelTransfer()
            }
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: controller.selectedTransferAvailable
                ? "USE [ / ] TO INSPECT. ENTER COMMITS. BACKSPACE ABORTS."
                : "UNAVAILABLE: INSUFFICIENT PROPELLANT FOR THIS PLAN."
            color: controller.selectedTransferAvailable ? Theme.textMuted : Theme.danger
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: "Prototype arc plans only. Manual waypoint plotting and final route planning are deferred. Manual steering is still intent only."
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
        }

    }
}
