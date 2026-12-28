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

    SimulationController {
        id: simulationController
    }

    // The confirmed A/D and H/L layouts are accepted as aliases for now.
    // Input is tracked as intent; propulsion force and fuel rules are not yet
    // defined, so this deliberately does not apply thrust to the simulation.
    Item {
        id: keyboardHandler
        width: 0
        height: 0
        focus: true

        property bool aHeld: false
        property bool dHeld: false
        property bool hHeld: false
        property bool lHeld: false

        function updateSteering() {
            const left = aHeld || hHeld
            const right = dHeld || lHeld
            if (left === right) {
                simulationController.clearSteering()
            } else if (left) {
                simulationController.setSteeringLeft()
            } else {
                simulationController.setSteeringRight()
            }
        }

        function clearHeldKeys() {
            aHeld = false
            dHeld = false
            hHeld = false
            lHeld = false
            updateSteering()
        }

        Component.onCompleted: forceActiveFocus()
        onActiveFocusChanged: {
            if (!activeFocus)
                clearHeldKeys()
        }

        Keys.onPressed: (event) => {
            if (event.isAutoRepeat)
                return

            switch (event.key) {
            case Qt.Key_A:
                aHeld = true
                break
            case Qt.Key_D:
                dHeld = true
                break
            case Qt.Key_H:
                hHeld = true
                break
            case Qt.Key_L:
                lHeld = true
                break
            default:
                return
            }

            updateSteering()
            event.accepted = true
        }

        Keys.onReleased: (event) => {
            if (event.isAutoRepeat)
                return

            switch (event.key) {
            case Qt.Key_A:
                aHeld = false
                break
            case Qt.Key_D:
                dHeld = false
                break
            case Qt.Key_H:
                hHeld = false
                break
            case Qt.Key_L:
                lHeld = false
                break
            default:
                return
            }

            updateSteering()
            event.accepted = true
        }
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

    footer: Rectangle {
        implicitHeight: 30
        color: Theme.surface
        border.color: Theme.border
        border.width: 1

        Label {
            anchors.fill: parent
            anchors.leftMargin: 14
            verticalAlignment: Text.AlignVCenter
            text: "ORBITAL RUNTIME LINKED     /     FIXED STEP 120 HZ     /     STEERING INTENT: "
                  + simulationController.steeringIntent
                  + "     /     PROPULSION NOT CONFIGURED"
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
    }
}
