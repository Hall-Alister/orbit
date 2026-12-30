import QtQuick

// Keyboard-only flight, prototype-navigation, and station-menu input adapter.
// In flight, A/D and H/L drive manual lateral thrust while Space toggles
// deploy/pause/resume, X stows the expedition, R runs an emergency repair, the
// transfer keys select, commit, or abort a prototype arc plan, and M opens the
// station menu while stowed. While docked, the arrow keys or W/S move the menu
// selection, Enter activates, Escape or Backspace goes back, and M closes the
// menu at the main screen.
Item {
    id: root

    required property var controller

    width: 0
    height: 0
    focus: true

    property bool aHeld: false
    property bool dHeld: false
    property bool hHeld: false
    property bool lHeld: false

    function updateSteering() {
        const left = aHeld || hHeld
        const right = dHeld || lHeld

        if (left === right) {
            controller.clearSteering()
        } else if (left) {
            controller.setSteeringLeft()
        } else {
            controller.setSteeringRight()
        }
    }

    function clearHeldKeys() {
        aHeld = false
        dHeld = false
        hHeld = false
        lHeld = false
        updateSteering()
    }

    Component.onCompleted: forceActiveFocus()

    onActiveFocusChanged: {
        if (!activeFocus)
            clearHeldKeys()
    }

    Keys.onPressed: (event) => {
        if (event.isAutoRepeat)
            return

        if (controller.isDocked) {
            switch (event.key) {
            case Qt.Key_Up:
            case Qt.Key_W:
                controller.menuUp()
                event.accepted = true
                return
            case Qt.Key_Down:
            case Qt.Key_S:
                controller.menuDown()
                event.accepted = true
                return
            case Qt.Key_Return:
            case Qt.Key_Enter:
                controller.menuActivate()
                event.accepted = true
                return
            case Qt.Key_Escape:
            case Qt.Key_Backspace:
                controller.menuBack()
                event.accepted = true
                return
            case Qt.Key_M:
                controller.toggleStationMenu()
                event.accepted = true
                return
            default:
                return
            }
        }

        switch (event.key) {
        case Qt.Key_A:
            aHeld = true
            break
        case Qt.Key_D:
            dHeld = true
            break
        case Qt.Key_H:
            hHeld = true
            break
        case Qt.Key_L:
            lHeld = true
            break
        case Qt.Key_Space:
            controller.toggleSimulation()
            event.accepted = true
            return
        case Qt.Key_X:
            controller.stopSimulation()
            event.accepted = true
            return
        case Qt.Key_BracketLeft:
            controller.selectPreviousTransfer()
            event.accepted = true
            return
        case Qt.Key_BracketRight:
            controller.selectNextTransfer()
            event.accepted = true
            return
        case Qt.Key_Return:
        case Qt.Key_Enter:
            controller.commitSelectedTransfer()
            event.accepted = true
            return
        case Qt.Key_Backspace:
            controller.cancelTransfer()
            event.accepted = true
            return
        case Qt.Key_R:
            controller.emergencyRepair()
            event.accepted = true
            return
        case Qt.Key_M:
            if (controller.state === "STOWED") {
                controller.openStationMenu()
                event.accepted = true
            }
            return
        default:
            return
        }

        updateSteering()
        event.accepted = true
    }

    Keys.onReleased: (event) => {
        if (event.isAutoRepeat)
            return

        switch (event.key) {
        case Qt.Key_A:
            aHeld = false
            break
        case Qt.Key_D:
            dHeld = false
            break
        case Qt.Key_H:
            hHeld = false
            break
        case Qt.Key_L:
            lHeld = false
            break
        default:
            return
        }

        updateSteering()
        event.accepted = true
    }
}
