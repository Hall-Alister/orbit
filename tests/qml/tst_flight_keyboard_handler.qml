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
        property string transferAction: ""
        property string flightAction: ""

        function toggleSimulation() {
            flightAction = "TOGGLE"
        }

        function stopSimulation() {
            flightAction = "STOW"
        }

        function selectPreviousTransfer() {
            transferAction = "PREV"
        }

        function selectNextTransfer() {
            transferAction = "NEXT"
        }

        function commitSelectedTransfer() {
            transferAction = "COMMIT"
        }

        function cancelTransfer() {
            transferAction = "CANCEL"
        }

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
        controller.transferAction = ""
        controller.flightAction = ""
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

    function test_transferKeysCallController() {
        keyPress(Qt.Key_BracketRight)
        compare(controller.transferAction, "NEXT")
        keyRelease(Qt.Key_BracketRight)

        keyPress(Qt.Key_BracketLeft)
        compare(controller.transferAction, "PREV")
        keyRelease(Qt.Key_BracketLeft)

        keyPress(Qt.Key_Return)
        compare(controller.transferAction, "COMMIT")
        keyRelease(Qt.Key_Return)

        keyPress(Qt.Key_Backspace)
        compare(controller.transferAction, "CANCEL")
        keyRelease(Qt.Key_Backspace)
    }

    function test_spaceAndXKeysCallController() {
        keyPress(Qt.Key_Space)
        compare(controller.flightAction, "TOGGLE")
        keyRelease(Qt.Key_Space)

        keyPress(Qt.Key_X)
        compare(controller.flightAction, "STOW")
        keyRelease(Qt.Key_X)
    }
}
