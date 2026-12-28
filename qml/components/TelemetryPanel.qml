import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    color: Theme.surface
    border.color: Theme.border
    border.width: 1
    radius: Theme.cornerRadius

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 14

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
            spacing: 5
            Label {
                text: "APPLICATION STATUS"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: "READY / IDLE"
                color: Theme.success
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 5
            Label {
                text: "ACTIVE SATELLITE"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: "NONE"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 5
            Label {
                text: "CORE MODULE"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 10
            }
            Label {
                text: "LINKED / IDLE"
                color: Theme.accent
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
            text: "SYSTEM MESSAGES"
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: "Awaiting deployment orders. No expedition is currently active."
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
        }

        Item { Layout.fillHeight: true }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: "Telemetry values will be supplied by the simulation core. This panel contains presentation only."
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
    }
}
