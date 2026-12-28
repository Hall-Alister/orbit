import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    color: Theme.background
    border.color: Theme.border
    border.width: 1
    radius: Theme.cornerRadius
    clip: true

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
        anchors.centerIn: parent
        width: Math.min(root.width * 0.76, root.height * 0.76)
        height: width

        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.88
            height: width
            radius: width / 2
            color: "transparent"
            border.color: Theme.accent
            border.width: 1
            opacity: 0.55
        }

        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.58
            height: width
            radius: width / 2
            color: "transparent"
            border.color: Theme.textMuted
            border.width: 1
            opacity: 0.4
        }

        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.25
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
                font.pixelSize: 10
                font.bold: true
            }
        }

        Rectangle {
            x: parent.width * 0.82
            y: parent.height * 0.48
            width: 9
            height: 9
            radius: 2
            rotation: 45
            color: Theme.warning
            border.color: Theme.background
            border.width: 1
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
            text: "EARTH REFERENCE FRAME  /  SIMULATION IDLE"
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
    }

    Label {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        text: "NO SATELLITE DEPLOYED"
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSmall
    }
}
