import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root

    objectName: "componentConditionSection"
    property var entries: []
    property var theme
    readonly property int displayedEntryCount: entryRepeater.count
    readonly property bool noSatelliteVisible: entries.length === 0

    function statusTextAt(index) {
        const item = entryRepeater.itemAt(index)
        return item ? item.statusText : ""
    }

    function statusVisibleAt(index) {
        const item = entryRepeater.itemAt(index)
        return item ? item.statusVisible : false
    }

    spacing: 5

    Label {
        text: "COMPONENT CONDITION"
        color: root.theme.text
        font.family: root.theme.fontFamily
        font.pixelSize: root.theme.fontBody
        font.bold: true
    }

    Label {
        objectName: "noSatelliteLabel"
        visible: root.noSatelliteVisible
        text: "NO SATELLITE"
        color: root.theme.textMuted
        font.family: root.theme.fontFamily
        font.pixelSize: 9
    }

    Repeater {
        id: entryRepeater
        model: root.entries
        delegate: ColumnLayout {
            required property var modelData
            required property int index
            readonly property string statusText: modelData.status
            readonly property bool statusVisible: modelData.warningLevel > 0 || modelData.destroyed
            Layout.fillWidth: true
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: 5

                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: (modelData.slotLabel.length > 0
                        ? modelData.slotLabel + " / " : "") + modelData.partName
                    color: root.theme.text
                    font.family: root.theme.fontFamily
                    font.pixelSize: 9
                }
                Label {
                    text: modelData.conditionPercent.toFixed(0) + "%"
                    color: modelData.destroyed ? root.theme.danger
                        : (modelData.warningLevel > 0 ? root.theme.warning : root.theme.success)
                    font.family: root.theme.fontFamily
                    font.pixelSize: 9
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 5
                color: root.theme.background
                border.color: root.theme.border
                border.width: 1
                radius: 2

                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: Math.max(0, parent.width
                        * Math.max(0, Math.min(1,
                            modelData.conditionPercent / 100)))
                    radius: 2
                    color: modelData.destroyed ? root.theme.danger
                        : (modelData.warningLevel > 0 ? root.theme.warning : root.theme.success)
                }
            }

            Label {
                objectName: "condition-status-" + index
                visible: parent.statusVisible
                text: parent.statusText
                color: modelData.destroyed ? root.theme.danger : root.theme.warning
                font.family: root.theme.fontFamily
                font.pixelSize: 9
                font.bold: true
            }
        }
    }
}
