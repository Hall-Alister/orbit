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

    readonly property real minDim: Math.min(width, height)
    readonly property real displayRadiusPx: Math.max(40, minDim * 0.39)
    readonly property real earthRadiusKm: 3000.0
    readonly property real maximumRadiusKm: {
        let maxRadius = 7000.0
        const c = root.controller
        if (!c)
            return maxRadius

        const lists = [
            c.currentOrbitPathKm,
            c.selectedTransferArcKm,
            c.selectedTransferOrbitKm,
            c.otherTransferArcKm,
            c.otherTransferOrbitKm,
            c.flightTrailKm
        ]
        for (let listIndex = 0; listIndex < lists.length; ++listIndex) {
            const list = lists[listIndex]
            if (!list)
                continue
            for (let pointIndex = 0; pointIndex < list.length; ++pointIndex) {
                const point = list[pointIndex]
                if (!point)
                    continue
                const radius = Math.hypot(point.x, point.y)
                if (radius > maxRadius)
                    maxRadius = radius
            }
        }
        const contacts = c.debrisContacts
        if (contacts) {
            for (let contactIndex = 0; contactIndex < contacts.length; ++contactIndex) {
                const contact = contacts[contactIndex]
                if (!contact)
                    continue
                const x = contact.xKm
                const y = contact.yKm
                if (typeof x !== "number" || typeof y !== "number"
                    || !isFinite(x) || !isFinite(y))
                    continue
                const radius = Math.hypot(x, y)
                if (radius > maxRadius)
                    maxRadius = radius
            }
        }
        if (c.isDeployed) {
            const satelliteRadius = Math.hypot(c.satelliteXKm, c.satelliteYKm)
                + c.captureRadiusKm
            if (satelliteRadius > maxRadius)
                maxRadius = satelliteRadius
        }
        return maxRadius
    }
    readonly property real viewRangeKm: Math.max(7600.0, maximumRadiusKm * 1.12)
    readonly property real scalePxPerKm: displayRadiusPx / viewRangeKm
    readonly property real earthDisplayRadiusPx: earthRadiusKm * scalePxPerKm
    readonly property bool hasActiveBurn: root.controller
        ? (root.controller.isManualBurnActive || root.controller.isTransferActive)
        : false

    function mapX(kmX) {
        return width / 2 + kmX * scalePxPerKm
    }

    function mapY(kmY) {
        return height / 2 - kmY * scalePxPerKm
    }

    function paintPath(ctx, points, closed, color, lineWidth, alpha,
                       dashed, dashLength, gapLength) {
        if (!points || points.length < 2)
            return

        ctx.save()
        ctx.globalAlpha = alpha
        ctx.strokeStyle = "" + color
        ctx.lineWidth = lineWidth

        if (!dashed) {
            ctx.beginPath()
            for (let i = 0; i < points.length; ++i) {
                const x = mapX(points[i].x)
                const y = mapY(points[i].y)
                if (i === 0)
                    ctx.moveTo(x, y)
                else
                    ctx.lineTo(x, y)
            }
            if (closed)
                ctx.closePath()
            ctx.stroke()
            ctx.restore()
            return
        }

        const segmentCount = closed ? points.length : points.length - 1
        for (let i = 0; i < segmentCount; ++i) {
            const a = points[i]
            const b = points[(i + 1) % points.length]
            const x1 = mapX(a.x)
            const y1 = mapY(a.y)
            const x2 = mapX(b.x)
            const y2 = mapY(b.y)
            const dx = x2 - x1
            const dy = y2 - y1
            const length = Math.hypot(dx, dy)
            if (length <= 0)
                continue
            const ux = dx / length
            const uy = dy / length
            let cursor = 0
            while (cursor < length) {
                const end = Math.min(cursor + dashLength, length)
                ctx.beginPath()
                ctx.moveTo(x1 + ux * cursor, y1 + uy * cursor)
                ctx.lineTo(x1 + ux * end, y1 + uy * end)
                ctx.stroke()
                cursor += dashLength + gapLength
            }
        }
        ctx.restore()
    }

    function paintDashedCircle(ctx, cx, cy, radius, color, lineWidth,
                               alpha, dashCount) {
        if (!(radius > 1.0) || !(dashCount > 0))
            return
        ctx.save()
        ctx.globalAlpha = alpha
        ctx.strokeStyle = "" + color
        ctx.lineWidth = lineWidth
        const step = Math.PI * 2 / dashCount
        for (let i = 0; i < dashCount; ++i) {
            const start = i * step
            ctx.beginPath()
            ctx.arc(cx, cy, radius, start, start + step * 0.55)
            ctx.stroke()
        }
        ctx.restore()
    }

    function paintDebris(ctx, contact) {
        if (!contact)
            return
        const x = mapX(contact.xKm)
        const y = mapY(contact.yKm)
        if (!isFinite(x) || !isFinite(y))
            return

        ctx.save()
        if (contact.isLarge) {
            const size = 7
            ctx.beginPath()
            ctx.moveTo(x - size, y - size)
            ctx.lineTo(x + size, y - size)
            ctx.lineTo(x + size, y + size)
            ctx.lineTo(x - size, y + size)
            ctx.closePath()
            ctx.globalAlpha = 0.24
            ctx.fillStyle = "" + Theme.danger
            ctx.fill()
            ctx.globalAlpha = 1.0
            ctx.strokeStyle = "" + Theme.danger
            ctx.lineWidth = 1.8
            ctx.stroke()

            const progress = Math.max(0, Math.min(1, contact.progress || 0))
            if (progress > 0) {
                ctx.beginPath()
                ctx.strokeStyle = "" + Theme.warning
                ctx.lineWidth = 2.2
                ctx.arc(x, y, 11, -Math.PI / 2,
                        -Math.PI / 2 + Math.PI * 2 * progress)
                ctx.stroke()
            }
            if (contact.isInRange) {
                ctx.beginPath()
                ctx.strokeStyle = "" + Theme.success
                ctx.lineWidth = 1.2
                ctx.arc(x, y, 15, 0, Math.PI * 2)
                ctx.stroke()
            }
        } else {
            ctx.beginPath()
            ctx.moveTo(x, y - 6)
            ctx.lineTo(x + 6, y)
            ctx.lineTo(x, y + 6)
            ctx.lineTo(x - 6, y)
            ctx.closePath()
            ctx.fillStyle = "" + Theme.text
            ctx.fill()
            ctx.strokeStyle = "" + Theme.background
            ctx.lineWidth = 1
            ctx.stroke()
            if (contact.isInRange) {
                ctx.beginPath()
                ctx.strokeStyle = "" + Theme.success
                ctx.lineWidth = 1.2
                ctx.arc(x, y, 10, 0, Math.PI * 2)
                ctx.stroke()
            }
        }
        ctx.restore()
    }

    function paintScene(ctx) {
        ctx.clearRect(0, 0, width, height)
        if (!root.controller)
            return

        const c = root.controller
        const centerX = width / 2
        const centerY = height / 2
        const earthRadiusPx = root.earthDisplayRadiusPx

        ctx.save()
        ctx.beginPath()
        ctx.arc(centerX, centerY, earthRadiusPx, 0, Math.PI * 2)
        ctx.fillStyle = "" + Theme.accentSoft
        ctx.fill()
        ctx.globalAlpha = 0.8
        ctx.strokeStyle = "" + Theme.accent
        ctx.lineWidth = 1
        ctx.stroke()
        ctx.restore()

        paintPath(ctx, c.currentOrbitPathKm, true, Theme.accent, 1.5, 0.72,
                  false, 0, 0)

        if (c.isDeployed) {
            paintPath(ctx, c.otherTransferOrbitKm, true, Theme.textMuted,
                      1.0, 0.65, true, 2, 5)
            paintPath(ctx, c.otherTransferArcKm, false, Theme.textMuted,
                      1.2, 0.7, true, 3, 4)
            paintPath(ctx, c.selectedTransferOrbitKm, true, Theme.warning,
                      1.9, 0.92, false, 0, 0)
            paintPath(ctx, c.selectedTransferArcKm, false, Theme.warning,
                      2.6, 0.98, false, 0, 0)
            paintPath(ctx, c.flightTrailKm, false, Theme.success,
                      1.4, 0.5, false, 0, 0)
        }

        if (c.isDeployed) {
            const satelliteX = mapX(c.satelliteXKm)
            const satelliteY = mapY(c.satelliteYKm)
            paintDashedCircle(ctx, satelliteX, satelliteY,
                              c.captureRadiusKm * scalePxPerKm,
                              Theme.success, 1.0, 0.45, 30)
            const contacts = c.debrisContacts
            if (contacts) {
                for (let i = 0; i < contacts.length; ++i)
                    paintDebris(ctx, contacts[i])
            }
        }

        if (c.isDeployed) {
            const satelliteX = mapX(c.satelliteXKm)
            const satelliteY = mapY(c.satelliteYKm)
            const velocityX = c.satelliteVelocityXKmPerSecond
            const velocityY = c.satelliteVelocityYKmPerSecond
            const speed = Math.hypot(velocityX, velocityY)
            const heading = speed > 0 ? Math.atan2(-velocityY, velocityX) : 0

            ctx.save()
            const accelerationX = c.thrustAccelerationXKmPerSecondSquared
            const accelerationY = c.thrustAccelerationYKmPerSecondSquared
            const accelerationLength = Math.hypot(accelerationX, accelerationY)
            if (accelerationLength > 1e-12) {
                const directionX = accelerationX / accelerationLength
                const directionY = -accelerationY / accelerationLength
                const baseX = satelliteX + directionX * 20
                const baseY = satelliteY + directionY * 20
                const tipX = satelliteX + directionX * 34
                const tipY = satelliteY + directionY * 34
                const perpendicularX = -directionY
                const perpendicularY = directionX
                ctx.beginPath()
                ctx.moveTo(tipX, tipY)
                ctx.lineTo(baseX + perpendicularX * 5, baseY + perpendicularY * 5)
                ctx.lineTo(baseX - perpendicularX * 5, baseY - perpendicularY * 5)
                ctx.closePath()
                ctx.fillStyle = "" + Theme.warning
                ctx.fill()
            }

            if (root.hasActiveBurn) {
                ctx.beginPath()
                ctx.arc(satelliteX, satelliteY, 14, 0, Math.PI * 2)
                ctx.globalAlpha = 0.7
                ctx.strokeStyle = "" + Theme.warning
                ctx.lineWidth = 1.2
                ctx.stroke()
                ctx.globalAlpha = 1.0
            }

            ctx.translate(satelliteX, satelliteY)
            ctx.rotate(heading)
            ctx.beginPath()
            ctx.moveTo(12, 0)
            ctx.lineTo(-7, -5)
            ctx.lineTo(-3, 0)
            ctx.lineTo(-7, 5)
            ctx.closePath()
            ctx.fillStyle = "" + Theme.success
            ctx.fill()
            ctx.lineWidth = 1.5
            ctx.strokeStyle = "" + Theme.background
            ctx.stroke()
            ctx.restore()
        }
    }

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

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            root.paintScene(ctx)
        }
    }

    Timer {
        id: repaintTimer
        interval: 33
        repeat: true
        running: root.controller
            ? (root.controller.isDeployed && root.controller.isRunning)
            : false
        onTriggered: canvas.requestPaint()
    }

    Connections {
        target: root.controller
        enabled: root.controller !== null

        function onVisualizationChanged() { canvas.requestPaint() }
        function onSalvageChanged() { canvas.requestPaint() }
        function onStateChanged() { canvas.requestPaint() }
        function onNavigationChanged() { canvas.requestPaint() }
        function onSteeringIntentChanged() { canvas.requestPaint() }
        function onFlightStatusChanged() { canvas.requestPaint() }
    }

    Component.onCompleted: canvas.requestPaint()

    Label {
        anchors.centerIn: parent
        visible: root.earthDisplayRadiusPx > 32
        text: "EARTH"
        color: Theme.text
        font.family: Theme.fontFamily
        font.pixelSize: 12
        font.bold: true
    }

    Column {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 4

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
        Label {
            text: "VIEW RANGE " + root.viewRangeKm.toFixed(0)
                + " KM  /  STYLIZED EARTH"
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 9
        }
        Label {
            text: "DEBRIS: "
                + (root.controller ? root.controller.debrisContacts.length : 0)
                + "  /  CAPTURE RADIUS "
                + (root.controller
                   ? root.controller.captureRadiusKm.toFixed(0) : "400")
                + " KM (PROTOTYPE)"
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 9
        }
    }

    Column {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 4

        Label {
            anchors.right: parent.right
            text: "PROTOTYPE COAST RATE "
                + (root.controller
                   ? root.controller.coastTimeScale.toFixed(0)
                   : "30") + "X"
            color: Theme.warning
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
        Label {
            anchors.right: parent.right
            text: "THRUST: "
                + (root.controller ? root.controller.thrustState : "STOWED")
            color: root.hasActiveBurn ? Theme.warning : Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
        Label {
            anchors.right: parent.right
            text: "TRANSFER: "
                + (root.controller ? root.controller.transferState : "IDLE")
            color: root.controller && root.controller.isTransferActive
                ? Theme.warning : Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
        Label {
            anchors.right: parent.right
            text: "CARGO: "
                + (root.controller
                   ? root.controller.cargoMassKg.toFixed(2) + " / "
                     + root.controller.cargoCapacityKg.toFixed(0) + " KG"
                   : "0.00 KG")
            color: root.controller && root.controller.cargoMassKg > 0
                ? Theme.success : Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 10
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 16
        width: legend.implicitWidth + 16
        height: legend.implicitHeight + 12
        radius: 4
        color: Qt.rgba(0.071, 0.094, 0.125, 0.88)
        border.color: Theme.border
        border.width: 1

        Column {
            id: legend
            anchors.centerIn: parent
            spacing: 3

            Row {
                spacing: 6
                Rectangle { width: 14; height: 2; color: Theme.accent; anchors.verticalCenter: parent.verticalCenter }
                Label { text: "CURRENT ORBIT"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
            }
            Row {
                spacing: 6
                Rectangle { width: 14; height: 3; color: Theme.warning; anchors.verticalCenter: parent.verticalCenter }
                Label { text: "SELECTED PROTOTYPE ARC"; color: Theme.warning; font.family: Theme.fontFamily; font.pixelSize: 9 }
            }
            Row {
                spacing: 6
                Rectangle { width: 14; height: 1; color: Theme.textMuted; anchors.verticalCenter: parent.verticalCenter }
                Label { text: "OTHER PROTOTYPE ARC"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
            }
            Row {
                spacing: 6
                Rectangle { width: 14; height: 2; color: Theme.success; anchors.verticalCenter: parent.verticalCenter }
                Label { text: "FLIGHT TRAIL"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
            }
            Row {
                spacing: 6
                Rectangle { width: 12; height: 12; color: "transparent"; anchors.verticalCenter: parent.verticalCenter
                    Rectangle { width: 7; height: 7; rotation: 45; anchors.centerIn: parent; color: Theme.text }
                }
                Label { text: "SMALL DEBRIS"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
            }
            Row {
                spacing: 6
                Rectangle { width: 12; height: 12; color: "transparent"; border.color: Theme.danger; border.width: 1.5; anchors.verticalCenter: parent.verticalCenter }
                Label { text: "LARGE DEBRIS (3 PASSES)"; color: Theme.danger; font.family: Theme.fontFamily; font.pixelSize: 9 }
            }
            Row {
                spacing: 6
                Rectangle { width: 14; height: 2; color: Theme.success; opacity: 0.75; anchors.verticalCenter: parent.verticalCenter }
                Label { text: "CAPTURE ENVELOPE"; color: Theme.success; font.family: Theme.fontFamily; font.pixelSize: 9 }
            }
        }
    }

    Label {
        anchors.left: parent.left
        anchors.leftMargin: 198
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 14
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: root.controller && root.controller.isDeployed
            ? "SPACE DEPLOY/PAUSE  |  A/D OR H/L THRUST  |  [ ] SELECT ARC  |  ENTER COMMIT  |  BKSP ABORT  |  X STOW"
            : "SATELLITE STOWED  /  PRESS SPACE TO DEPLOY"
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: 10
    }
}
