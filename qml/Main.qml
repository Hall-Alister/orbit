import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    visible: true
    width: 1280
    height: 800
    minimumWidth: 960
    minimumHeight: 620
    title: "Orbit Janitor"
    color: Theme.background
    // D-132: closing the window during an active flight loses the active
    // satellite. The controller marks it as lost debris and saves that first.
    onClosing: simulationController.quitApplication()

    SimulationController {
        id: simulationController

        Component.onCompleted: loadSavedCampaign()
    }

    // Keyboard-only controls: Space launches/pauses/resumes, A/D or H/L
    // applies manual thrust, X stows, R does an emergency repair, M opens the
    // station menu while stowed, [ and ] select a prototype transfer, Enter
    // commits it, and Backspace aborts it. The station menu uses the arrow
    // keys or W/S, Enter, Escape or Backspace, and M to close at the main menu.
    FlightKeyboardHandler {
        controller: simulationController
    }

    header: ToolBar {
        background: Rectangle {
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            spacing: 12

            Label {
                text: "ORBIT JANITOR"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontHeading
                font.bold: true
            }

            Rectangle {
                width: 1
                height: 22
                color: Theme.border
            }

            Label {
                text: "ORBITAL MAINTENANCE SYSTEM"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSmall
            }

            Item { Layout.fillWidth: true }

            Label {
                text: simulationController.state === "RUNNING" ? "EXPEDITION ACTIVE" : "EXPEDITION " + simulationController.state
                color: Theme.accent
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSmall
            }

            Button {
                text: "SETTINGS"
                focusPolicy: Qt.NoFocus
                onClicked: simulationController.openSettings()
            }

            Button {
                text: "SAVE"
                focusPolicy: Qt.NoFocus
                onClicked: simulationController.saveGame()
            }

            Button {
                text: "STATION"
                focusPolicy: Qt.NoFocus
                onClicked: simulationController.toggleStationMenu()
            }

            Button {
                text: "NEW RUN"
                focusPolicy: Qt.NoFocus
                onClicked: simulationController.requestNewRun()
            }

            Button {
                text: "QUIT"
                focusPolicy: Qt.NoFocus
                onClicked: simulationController.quitApplication()
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14

        OrbitalViewport {
            controller: simulationController
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        TelemetryPanel {
            controller: simulationController
            Layout.preferredWidth: 285
            Layout.minimumWidth: 245
            Layout.fillHeight: true
        }
    }

    StationMenu {
        anchors.fill: parent
        controller: simulationController
    }

    footer: Rectangle {
        implicitHeight: 30
        color: Theme.surface
        border.color: Theme.border
        border.width: 1

        Label {
            anchors.fill: parent
            anchors.leftMargin: 14
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            text: "SIM 120 HZ  /  COAST RATE "
                  + simulationController.coastTimeScale.toFixed(0)
                  + "X (PROTOTYPE)  /  THRUST: " + simulationController.thrustState
                  + "  /  TRANSFER: " + simulationController.transferState
                  + "  /  " + simulationController.basePowerText
                  + "  /  " + simulationController.frameConditionText
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
    }
}
