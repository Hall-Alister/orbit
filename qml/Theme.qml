pragma Singleton

import QtQuick

// Semantic tokens keep components independent from specific palette values.
// Future theme and Omarchy adapters can replace these roles centrally.
QtObject {
    readonly property color background: "#0b0e12"
    readonly property color surface: "#121820"
    readonly property color surfaceRaised: "#19232d"
    readonly property color border: "#34404c"

    readonly property color text: "#d8e0e8"
    readonly property color textMuted: "#82909e"
    readonly property color accent: "#72c7c4"
    readonly property color accentSoft: "#294b50"
    readonly property color warning: "#e4b86a"
    readonly property color danger: "#df7777"
    readonly property color success: "#8ac49a"

    readonly property string fontFamily: "JetBrains Mono"
    readonly property int fontSmall: 11
    readonly property int fontBody: 13
    readonly property int fontHeading: 16
    readonly property int cornerRadius: 6
    readonly property int spacing: 12
}
