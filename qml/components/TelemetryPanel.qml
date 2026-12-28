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

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: "Initial circular orbit. Orbital motion is simulated by the C++ core; steering and salvage systems are not connected yet."
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
        }

    }
}
