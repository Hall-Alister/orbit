import QtQuick
import Quickshell
import qs.Commons
import qs.Commons as Commons
import qs.Ui

Panel {
  id: root
  moduleName: "io.github.orbitjanitor.orbit-janitor"
  manageIpc: false

  property var anchorItem: null
  property var hostWidget: null
  readonly property color foreground: bar ? bar.foreground : Commons.Color.foreground
  readonly property color background: Commons.Color.background
  readonly property color accent: Commons.Color.accent
  readonly property color muted: Commons.Color.muted
  readonly property color urgent: Commons.Color.urgent
  readonly property color surface: Commons.Color.popups.background
  readonly property string contentFontFamily: bar ? bar.fontFamily : Style.font.family

  function open() { root.controller.show() }
  function close() { root.controller.hide() }
  function toggle() { root.opened ? root.close() : root.open() }
  function closeForPopoutSwitch() { root.popoutSwitchClosing = true; root.close(); Qt.callLater(function() { root.popoutSwitchClosing = false }) }
  function switchPanel(direction) {
    if (root.bar && typeof root.bar.switchPanelFrom === "function")
      return root.bar.switchPanelFrom(root.hostWidget || root, direction)
    return false
  }

  KeyboardPanel {
    id: panel
    anchorItem: root.anchorItem
    owner: root.hostWidget || root
    bar: root.bar
    open: root.opened
    focusTarget: playfield
    contentWidth: panel.fittedContentWidth(Style.space(740))
    contentHeight: panel.fittedContentHeight(content.implicitHeight)

    PanelKeyCatcher {
      id: keyCatcher
      anchors.fill: parent
      onCloseRequested: root.close()
      onTabRequested: function(direction) { root.switchPanel(direction) }

      Rectangle {
        anchors.fill: parent
        color: root.surface
        radius: Style.cornerRadius
        border.width: 1
        border.color: Commons.Color.popups.border
      }

      Column {
        id: content
        anchors.fill: parent
        anchors.margins: Style.space(16)
        spacing: Style.space(8)

        Row {
          width: parent.width
          spacing: Style.space(12)

          Text {
            text: "ORBIT JANITOR"
            color: root.foreground
            font.family: root.contentFontFamily
            font.pixelSize: Style.font.subtitle
            font.bold: true
          }
          Text {
            text: "SALVAGE FLIGHT SIMULATOR  /  " + (playfield.game.planet === "MARS" ? "MARS ORBIT" : "EARTH ORBIT")
            color: root.accent
            font.family: "monospace"
            font.pixelSize: 11
            anchors.verticalCenter: parent.verticalCenter
          }
          Item { width: 1; height: 1 }
        }

        GameView {
          id: playfield
          width: parent.width
          height: 410
          foreground: root.foreground
          background: root.background
          accent: root.accent
          muted: root.muted
          urgent: root.urgent
        }
      }
    }
  }

  onOpenedChanged: {
    if (opened) Qt.callLater(function() { playfield.forceActiveFocus() })
    else if (playfield.game.running) {
      playfield.game.running = false
      playfield.game.message = "SIMULATION PAUSED"
      playfield.game.messageTime = 2
      playfield.frame++
      playfield.requestPaint()
    }
  }
}
