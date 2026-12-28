import QtQuick

// Keyboard-only flight intent adapter. The component deliberately does not
// apply thrust: propulsion force, fuel use, and mass sources are separate
// gameplay rules that have not yet been defined.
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
