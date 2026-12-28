import QtQuick
import qs.Commons as Commons
import "OrbitModel.js" as Model

Item {
  id: root

  property var game: Model.newGame()
  property var controls: ({ up: false, down: false, left: false, right: false })
  property color foreground: Commons.Color.foreground
  property color background: Commons.Color.background
  property color accent: Commons.Color.accent
  property color muted: Commons.Color.muted
  property color urgent: Commons.Color.urgent
  property int frame: 0

  function startOrPause() {
    if (game.ended) return
    game.running = !game.running
    game.message = game.running ? "FLIGHT COMPUTER ONLINE" : "SIMULATION PAUSED"
    game.messageTime = 2
    frame++
    playfield.requestPaint()
    playfield.forceActiveFocus()
  }

  function reset() {
    game = Model.newGame()
    controls = ({ up: false, down: false, left: false, right: false })
    frame++
    playfield.forceActiveFocus()
  }

  function keyControl(key, pressed) {
    var next = ({ up: controls.up, down: controls.down, left: controls.left, right: controls.right })
    if (key === Qt.Key_W || key === Qt.Key_Up) next.up = pressed
    else if (key === Qt.Key_S || key === Qt.Key_Down) next.down = pressed
    else if (key === Qt.Key_A || key === Qt.Key_Left) next.left = pressed
    else if (key === Qt.Key_D || key === Qt.Key_Right) next.right = pressed
    controls = next
  }

  function inventorySummary(kind) {
    var count = 0
    for (var i = 0; i < game.inventory.length; i++) if (game.inventory[i].kind === kind) count++
    return count
  }

  Timer {
    interval: 16
    repeat: true
    running: root.game.running
    property double last: 0
    onTriggered: {
      var now = Date.now()
      var dt = last === 0 ? 0.016 : Math.min(0.05, (now - last) / 1000)
      last = now
      Model.update(root.game, dt, root.controls)
      root.frame++
      playfield.requestPaint()
    }
    onRunningChanged: if (!running) last = 0
  }

  Column {
    anchors.fill: parent
    spacing: 8

    Row {
      width: parent.width
      spacing: 16

      Column {
        width: parent.width * 0.68
        spacing: 5

        Canvas {
          id: playfield
          width: parent.width
          height: 332
          focus: true
          onPaint: {
            var ctx = getContext("2d")
            var w = width
            var h = height
            var cx = w * 0.5
            var cy = h * 0.52
            var scale = Math.min((w * 0.48) / 300, (h * 0.47) / 300)
            ctx.clearRect(0, 0, w, h)
            ctx.fillStyle = root.background.toString()
            ctx.fillRect(0, 0, w, h)

            ctx.strokeStyle = root.muted.toString()
            ctx.globalAlpha = 0.35
            ctx.lineWidth = 1
            for (var orbit = 90; orbit <= 270; orbit += 45) {
              ctx.beginPath()
              ctx.arc(cx, cy, orbit * scale, 0, Math.PI * 2)
              ctx.stroke()
            }
            ctx.globalAlpha = 1

            var planetRadius = root.game.planetRadius * scale
            ctx.fillStyle = root.accent.toString()
            ctx.beginPath()
            ctx.arc(cx, cy, planetRadius, 0, Math.PI * 2)
            ctx.fill()
            ctx.fillStyle = root.background.toString()
            ctx.font = "bold 10px monospace"
            ctx.textAlign = "center"
            ctx.fillText(root.game.planet === "MARS" ? "MARS" : "EARTH", cx, cy + 3)

            if (root.game.trail.length > 1) {
              ctx.strokeStyle = root.accent.toString()
              ctx.globalAlpha = 0.52
              ctx.beginPath()
              for (var t = 0; t < root.game.trail.length; t++) {
                var point = root.game.trail[t]
                var tx = cx + point.x * scale
                var ty = cy + point.y * scale
                if (t === 0) ctx.moveTo(tx, ty); else ctx.lineTo(tx, ty)
              }
              ctx.stroke()
              ctx.globalAlpha = 1
            }

            for (var i = 0; i < root.game.debris.length; i++) {
              var item = root.game.debris[i]
              var ix = cx + item.x * scale
              var iy = cy + item.y * scale
              ctx.fillStyle = item.kind === "traffic" ? root.urgent.toString()
                : (item.kind === "fuel" ? root.accent.toString()
                : (item.kind === "part" ? Qt.lighter(root.accent, 1.35).toString() : root.foreground.toString()))
              var size = Math.max(3, item.radius * scale * 1.5)
              if (item.kind === "traffic") {
                ctx.fillRect(ix - size, iy - 1, size * 2, 2)
                ctx.fillRect(ix - 1, iy - size, 2, size * 2)
              } else ctx.fillRect(ix - size / 2, iy - size / 2, size, size)
            }

            var sx = cx + root.game.position.x * scale
            var sy = cy + root.game.position.y * scale
            var heading = Math.atan2(root.game.velocity.y, root.game.velocity.x)
            ctx.save()
            ctx.translate(sx, sy)
            ctx.rotate(heading)
            ctx.fillStyle = root.foreground.toString()
            ctx.fillRect(-8, -5, 16, 10)
            ctx.fillStyle = root.accent.toString()
            ctx.fillRect(2, -3, 5, 6)
            for (var p = 0; p < root.game.parts.length; p++) {
              var part = root.game.parts[p]
              var angle = (p / Math.max(1, root.game.parts.length)) * Math.PI * 2
              var px = Math.cos(angle) * 11
              var py = Math.sin(angle) * 9
              var partColor = part.health < 45 ? root.urgent : Qt.lighter(root.accent, 1.2)
              ctx.fillStyle = partColor.toString()
              if (part.kind === "cpu") {
                ctx.fillRect(px - 2, py - 2, 4, 4)
              } else if (part.kind === "battery") {
                ctx.fillRect(px - 3, py - 2, 6, 4)
                ctx.fillRect(px + 3, py - 1, 1, 2)
              } else if (part.kind === "solar") {
                ctx.fillRect(px - 4, py - 2, 8, 4)
                ctx.strokeStyle = root.background.toString()
                ctx.beginPath(); ctx.moveTo(px, py - 2); ctx.lineTo(px, py + 2); ctx.stroke()
              } else if (part.kind === "insulation") {
                ctx.beginPath(); ctx.moveTo(px, py - 3); ctx.lineTo(px + 3, py); ctx.lineTo(px, py + 3); ctx.lineTo(px - 3, py); ctx.closePath(); ctx.fill()
              } else if (part.kind === "thruster") {
                ctx.beginPath(); ctx.moveTo(px - 3, py - 2); ctx.lineTo(px + 3, py); ctx.lineTo(px - 3, py + 2); ctx.closePath(); ctx.fill()
              } else if (part.kind === "collector") {
                ctx.fillRect(px - 4, py - 1, 8, 2)
                ctx.fillRect(px + 3, py - 3, 2, 6)
              }
            }
            ctx.restore()

            if (!root.game.running) {
              ctx.fillStyle = Qt.rgba(0, 0, 0, 0.68).toString()
              ctx.fillRect(0, h - 32, w, 32)
              ctx.fillStyle = root.foreground.toString()
              ctx.textAlign = "left"
              ctx.font = "bold 12px monospace"
              ctx.fillText(root.game.message, 12, h - 12)
            }
          }
          Keys.onPressed: function(event) {
            if (event.isAutoRepeat) { event.accepted = true; return }
            if (event.key === Qt.Key_Space) root.startOrPause()
            else if (event.key === Qt.Key_R) root.reset()
            else if (event.key === Qt.Key_B) {
              Model.assemble(root.game)
              root.frame++
              playfield.requestPaint()
            } else if (event.key === Qt.Key_L) {
              Model.launchMars(root.game)
              root.frame++
              playfield.requestPaint()
            } else root.keyControl(event.key, true)
            event.accepted = true
          }
          Keys.onReleased: function(event) {
            root.keyControl(event.key, false)
            event.accepted = true
          }
          onActiveFocusChanged: if (activeFocus) requestPaint()
        }

        Text {
          width: parent.width
          text: { var revision = root.frame; return root.game.messageTime > 0 ? root.game.message : "FLIGHT COMPUTER // F = ma // COUNTER-BURN TO SLOW" }
          color: root.game.ended ? root.urgent : root.accent
          font.family: "monospace"
          font.pixelSize: 11
          elide: Text.ElideRight
        }
      }

      Column {
        width: parent.width * 0.32 - 16
        spacing: 8

        Text {
          text: "MISSION DATA"
          color: root.accent
          font.family: "monospace"
          font.bold: true
          font.pixelSize: 12
        }
        Text {
          text: { var revision = root.frame; return "MASS   " + Model.stats(root.game).mass.toFixed(1) + " kg"
            + "\nTHRUST " + Model.stats(root.game).thrust.toFixed(1) + " N"
            + "\nSPEED  " + Math.sqrt(root.game.velocity.x * root.game.velocity.x + root.game.velocity.y * root.game.velocity.y).toFixed(1) + " m/s" }
          color: root.foreground
          font.family: "monospace"
          font.pixelSize: 11
          lineHeight: 1.35
        }

        Rectangle { width: parent.width; height: 1; color: root.muted; opacity: 0.45 }

        Text {
          text: { var revision = root.frame; return "PROPELLANT " + root.game.fuel.toFixed(0) + " / " + root.game.fuelCapacity }
          color: root.game.fuel < 18 ? root.urgent : root.foreground
          font.family: "monospace"
          font.pixelSize: 11
        }
        Rectangle {
          width: parent.width
          height: 8
          color: Qt.darker(root.background, 1.2)
          Rectangle {
            width: parent.width * Math.max(0, Math.min(1, root.game.fuel / root.game.fuelCapacity))
            height: parent.height
            color: root.game.fuel < 18 ? root.urgent : root.accent
          }
        }
        Text {
          text: { var revision = root.frame; return "BATTERY   " + root.game.charge.toFixed(0) + " / " + Model.stats(root.game).batteryCapacity.toFixed(0) }
          color: root.foreground
          font.family: "monospace"
          font.pixelSize: 11
        }
        Text {
          text: { var revision = root.frame; return "HULL      " + Math.max(0, Math.round(root.game.health)) + "%"
            + "\nSCRAP     " + root.game.scrap
            + "\nPARTS     " + root.game.partsRecovered }
          color: root.foreground
          font.family: "monospace"
          font.pixelSize: 11
          lineHeight: 1.35
        }

        Rectangle { width: parent.width; height: 1; color: root.muted; opacity: 0.45 }

        Text {
          text: { var revision = root.frame; return "CRAFT HEALTH"
            + "\n" + partLine(0) + "\n" + partLine(1) + "\n" + partLine(2)
            + "\n" + partLine(3) + "\n" + partLine(4) + "\n" + partLine(5) }
          color: root.foreground
          font.family: "monospace"
          font.pixelSize: 9
          lineHeight: 1.2

          function partLine(index) {
            if (index >= root.game.parts.length) return "--"
            var part = root.game.parts[index]
            var names = ({ cpu: "CPU", battery: "BAT", solar: "SOL", insulation: "INS", thruster: "THR", collector: "PORT" })
            return names[part.kind] + "  " + part.health + "%  " + part.rarity.toUpperCase()
          }
        }

        Text {
          text: { var revision = root.frame; return "SALVAGE BIN" }
          color: root.accent
          font.family: "monospace"
          font.bold: true
          font.pixelSize: 12
        }
        Text {
          text: { var revision = root.frame; return "CPU " + root.inventorySummary("cpu") + "  BAT " + root.inventorySummary("battery")
            + "\nSOL " + root.inventorySummary("solar") + "  INS " + root.inventorySummary("insulation")
            + "\nTHR " + root.inventorySummary("thruster") + "  PORT " + root.inventorySummary("collector") }
          color: root.foreground
          font.family: "monospace"
          font.pixelSize: 10
          lineHeight: 1.35
        }
        Text {
          width: parent.width
          text: { var revision = root.frame; return "MARS TRANSFER\n" + Math.max(0, Math.floor(root.game.fuel)) + " / 82 FUEL" }
          color: root.game.planet === "MARS" ? root.accent : root.muted
          font.family: "monospace"
          font.pixelSize: 10
          lineHeight: 1.3
        }
      }
    }

    Text {
      width: parent.width
      text: "WASD / ARROWS: THRUST     SPACE: PAUSE     B: ASSEMBLE     L: MARS     R: RESET"
      color: root.muted
      font.family: "monospace"
      font.pixelSize: 9
      elide: Text.ElideRight
    }
  }
}
