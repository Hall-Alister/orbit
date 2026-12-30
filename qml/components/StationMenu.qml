import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Keyboard-driven station menu overlay (D-122, D-123): hangar, construction
// shop, Achievements, Easter eggs, Launch, storage/cargo transfer, save, and
// New Run. Settings is a top-bar placeholder, not a menu entry.
// The controller supplies the menu model and the selected index; this file
// only presents them. Visible while the satellite is docked.
Rectangle {
    id: root

    required property var controller

    visible: controller.isDocked
    color: Theme.background
    border.color: Theme.accent
    border.width: 2

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 12

        Label {
            Layout.fillWidth: true
            text: root.controller.stationHeader
            color: Theme.accent
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontHeading
            font.bold: true
            elide: Text.ElideRight
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: itemsColumn.implicitHeight
            clip: true

            Column {
                id: itemsColumn
                width: parent.width
                spacing: 8

                Repeater {
                    model: root.controller.stationMenuItems

                    Rectangle {
                        required property var modelData
                        required property int index

                        width: itemsColumn.width
                        implicitHeight: itemColumn.implicitHeight + 18
                        color: index === root.controller.stationMenuIndex
                               ? Theme.surfaceRaised
                               : Theme.surface
                        border.color: index === root.controller.stationMenuIndex
                                      ? Theme.accent
                                      : Theme.border
                        border.width: 1
                        radius: Theme.cornerRadius

                        Column {
                            id: itemColumn
                            anchors.fill: parent
                            anchors.margins: 9
                            spacing: 3

                            Label {
                                width: parent.width
                                text: (index === root.controller.stationMenuIndex ? "> " : "  ")
                                      + modelData.label
                                color: index === root.controller.stationMenuIndex
                                       ? Theme.accent
                                       : Theme.text
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSmall
                                font.bold: true
                                elide: Text.ElideRight
                            }

                            Label {
                                width: parent.width
                                visible: text.length > 0
                                text: modelData.detail
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSmall
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            text: root.controller.basePowerText
            color: root.controller.basePowerWarning ? Theme.warning : Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
        }

        Label {
            Layout.fillWidth: true
            text: "UP/DOWN OR W/S: MOVE   ENTER: SELECT   ESC OR BACKSPACE: BACK"
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
        }
    }
}
