import QtQuick
import QtTest
import "../../qml/components"

TestCase {
    id: testCase
    name: "ComponentConditionSection"
    when: windowShown
    width: 480
    height: 320

    property var entries: []

    QtObject {
        id: testTheme
        readonly property color text: "#d8e0e8"
        readonly property color textMuted: "#82909e"
        readonly property color background: "#0b0e12"
        readonly property color border: "#34404c"
        readonly property color warning: "#e4b86a"
        readonly property color danger: "#df7777"
        readonly property color success: "#8ac49a"
        readonly property string fontFamily: "JetBrains Mono"
        readonly property int fontBody: 13
    }

    ComponentConditionSection {
        id: section
        entries: testCase.entries
        theme: testTheme
        width: 280
    }

    function test_emptyCampaignShowsNoSatellite() {
        entries = []
        compare(section.displayedEntryCount, 0)
        verify(section.noSatelliteVisible)
    }

    function test_rowsShowDamageAndDestroyedLabels() {
        entries = [
            { slotLabel: "", partName: "FRAME", conditionPercent: 100,
              warningLevel: 0, status: "OPERATIONAL", destroyed: false },
            { slotLabel: "SLOT 4", partName: "SOLAR PANEL 1", conditionPercent: 0,
              warningLevel: 3, status: "DESTROYED", destroyed: true }
        ]
        compare(section.displayedEntryCount, 2)
        verify(!section.noSatelliteVisible)
        compare(section.statusTextAt(1), "DESTROYED")
        verify(section.statusVisibleAt(1))
    }
}
