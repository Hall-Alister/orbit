import QtQuick
import QtTest
import "../../qml/components"

TestCase {
    name: "FlightKeyboardHandler"
    when: windowShown

    width: 480
    height: 320

    QtObject {
        id: controller

        property string steeringIntent: "NEUTRAL"

        function setSteeringLeft() {
            steeringIntent = "LEFT"
        }

        function setSteeringRight() {
            steeringIntent = "RIGHT"
        }

        function clearSteering() {
            steeringIntent = "NEUTRAL"
        }
    }

    FlightKeyboardHandler {
        id: handler
        controller: controller
    }

    Item {
        id: focusSink
        width: 10
        height: 10
        focus: false
    }

    function init() {
        handler.forceActiveFocus()
        tryVerify(function() { return handler.activeFocus })
        compare(controller.steeringIntent, "NEUTRAL")
    }

    function cleanup() {
        handler.clearHeldKeys()
        handler.forceActiveFocus()
    }

    function test_aAndDKeysSetAndReleaseIntent() {
        keyPress(Qt.Key_A)
        compare(controller.steeringIntent, "LEFT")
        keyRelease(Qt.Key_A)
        compare(controller.steeringIntent, "NEUTRAL")

        keyPress(Qt.Key_D)
        compare(controller.steeringIntent, "RIGHT")
        keyRelease(Qt.Key_D)
        compare(controller.steeringIntent, "NEUTRAL")
    }

    function test_hAndLAlternativeLayout() {
        keyPress(Qt.Key_H)
        compare(controller.steeringIntent, "LEFT")
        keyRelease(Qt.Key_H)

        keyPress(Qt.Key_L)
        compare(controller.steeringIntent, "RIGHT")
        keyRelease(Qt.Key_L)
        compare(controller.steeringIntent, "NEUTRAL")
    }

    function test_opposingKeysCancelAndReleasingOneRestoresOther() {
        keyPress(Qt.Key_A)
        keyPress(Qt.Key_D)
        compare(controller.steeringIntent, "NEUTRAL")

        keyRelease(Qt.Key_D)
        compare(controller.steeringIntent, "LEFT")

        keyRelease(Qt.Key_A)
        compare(controller.steeringIntent, "NEUTRAL")
    }

    function test_focusLossClearsHeldInput() {
        keyPress(Qt.Key_A)
        compare(controller.steeringIntent, "LEFT")

        focusSink.forceActiveFocus()
        tryCompare(controller, "steeringIntent", "NEUTRAL")
        verify(!handler.activeFocus)
    }
}
