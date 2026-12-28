import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    property SimulationController controller

    color: Theme.background
    border.color: Theme.border
    border.width: 1
    radius: Theme.cornerRadius
    clip: true

    readonly property real orbitalDisplayRadius: Math.max(40, Math.min(width, height) * 0.39)
    readonly property real earthDisplayRadius: orbitalDisplayRadius * 0.43
    readonly property real satelliteDisplayX: width / 2
        + (controller ? controller.satelliteXKm / 7000.0 * orbitalDisplayRadius : 0)
    readonly property real satelliteDisplayY: height / 2
        - (controller ? controller.satelliteYKm / 7000.0 * orbitalDisplayRadius : 0)

    Item {
        anchors.fill: parent
        opacity: 0.22

        Repeater {
            model: Math.floor(root.width / 48)
            Rectangle {
                required property int index
                x: index * 48
                width: 1
                height: root.height
                color: Theme.border
            }
        }

        Repeater {
            model: Math.floor(root.height / 48)
            Rectangle {
                required property int index
                y: index * 48
                width: root.width
                height: 1
                color: Theme.border
            }
        }
    }

    Item {
        anchors.fill: parent

        Rectangle {
            x: parent.width / 2 - root.orbitalDisplayRadius
            y: parent.height / 2 - root.orbitalDisplayRadius
            width: root.orbitalDisplayRadius * 2
            height: width
            radius: width / 2
            color: "transparent"
            border.color: Theme.accent
            border.width: 1
            opacity: 0.65
        }

        Rectangle {
            anchors.centerIn: parent
            width: root.earthDisplayRadius * 2
            height: width
            radius: width / 2
            color: Theme.accentSoft
            border.color: Theme.accent
            border.width: 1

            Label {
                anchors.centerIn: parent
                text: "EARTH"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 12
                font.bold: true
            }
        }

        Rectangle {
            x: root.satelliteDisplayX - width / 2
            y: root.satelliteDisplayY - height / 2
            width: 12
            height: 12
            radius: 2
            color: Theme.success
            border.color: Theme.background
            border.width: 1
            visible: root.controller ? root.controller.isDeployed : false
            rotation: root.controller
                ? Math.atan2(-root.controller.satelliteXKm,
                             root.controller.satelliteYKm) * 180 / Math.PI
                : 0

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.top
                width: 2
                height: 8
                color: Theme.success
            }
        }

        Rectangle {
            x: root.satelliteDisplayX + 10
            y: root.satelliteDisplayY - 18
            width: 7
            height: 7
            radius: width / 2
            color: Theme.accent
            visible: root.controller ? root.controller.isDeployed : false
        }
    }

    Column {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 5

        Label {
            text: "ORBITAL PLAYFIELD"
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            font.bold: true
        }

        Label {
            text: "EARTH REFERENCE FRAME  /  "
                + (root.controller ? root.controller.state : "OFFLINE")
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
    }

    Label {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        text: root.controller && root.controller.isDeployed
            ? "LIVE ORBIT  /  7,000 KM INITIAL RADIUS"
            : "SATELLITE STOWED  /  AWAITING DEPLOYMENT"
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSmall
    }
}
