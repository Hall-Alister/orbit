import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property SimulationController controller

    readonly property real fuelFraction: controller && controller.propellantCapacityKg > 0
        ? Math.max(0, Math.min(1, controller.propellantMassKg / controller.propellantCapacityKg))
        : 0
    readonly property real cargoFraction: controller && controller.cargoCapacityKg > 0
        ? Math.max(0, Math.min(1, controller.cargoMassKg / controller.cargoCapacityKg))
        : 0
    readonly property string transferEffectText: {
        if (!controller)
            return ""
        if (!controller.hasSelectedTransferPreview)
            return "PREVIEW UNAVAILABLE - PLAN CANNOT BE FUNDED"
        return "EST. ORBIT: ECC " + controller.selectedTransferPostEccentricity.toFixed(4)
            + " / " + controller.selectedTransferPostPeriapsisKm.toFixed(0)
            + (controller.hasSelectedTransferPostApoapsis
               ? "-" + controller.selectedTransferPostApoapsisKm.toFixed(0)
               : " / OPEN") + " KM"
    }
    readonly property string toggleButtonText: {
        if (!controller)
            return "DEPLOY [SPACE]"
        if (!controller.isDeployed)
            return "DEPLOY [SPACE]"
        return controller.isRunning ? "PAUSE [SPACE]" : "RESUME [SPACE]"
    }
    readonly property string transferHintText: {
        if (!controller)
            return ""
        if (controller.isTransferActive)
            return "TRANSFER BURN ACTIVE. MANUAL STEERING LOCKED. BACKSPACE ABORTS."
        if (!controller.selectedTransferAvailable)
            return "UNAVAILABLE: NOT ENOUGH PROPELLANT FOR THIS ARC."
        if (!controller.canCommitTransfer)
            return "DEPLOY THE SATELLITE TO COMMIT THIS ARC."
        return "ENTER COMMITS THE SELECTED ARC. BACKSPACE ABORTS AN ACTIVE BURN."
    }

    color: Theme.surface
    border.color: Theme.border
    border.width: 1
    radius: Theme.cornerRadius

    ScrollView {
        anchors.fill: parent
        anchors.margins: 16
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: parent.width
            spacing: 10

            Label {
                text: "FLIGHT TELEMETRY"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                font.bold: true
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.border
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: computerColumn.implicitHeight + 16
                color: Theme.surfaceRaised
                border.color: Theme.border
                border.width: 1
                radius: Theme.cornerRadius

                ColumnLayout {
                    id: computerColumn
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 4

                    Label {
                        text: "FLIGHT COMPUTER"
                        color: Theme.accent
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: root.controller ? root.controller.flightComputerMessage : ""
                        color: Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        text: "STATE"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                    Label {
                        text: root.controller ? root.controller.state : "OFFLINE"
                        color: root.controller && root.controller.isRunning
                            ? Theme.success : Theme.accent
                        font.family: Theme.fontFamily
                        font.pixelSize: 12
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        text: "THRUST"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: root.controller ? root.controller.thrustState : "STOWED"
                        color: root.controller
                            && (root.controller.isManualBurnActive
                                || root.controller.isTransferActive)
                            ? Theme.warning : Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "PROPELLANT"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: root.controller
                            ? root.controller.propellantMassKg.toFixed(2)
                              + " / "
                              + root.controller.propellantCapacityKg.toFixed(1)
                              + " KG"
                            : "0.00 KG"
                        color: root.controller && root.controller.isManualFuelExhausted
                            ? Theme.danger : Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 8
                    color: Theme.background
                    border.color: Theme.border
                    border.width: 1
                    radius: 2

                    Rectangle {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: Math.max(0, parent.width * root.fuelFraction)
                        radius: 2
                        color: root.fuelFraction < 0.25 ? Theme.danger : Theme.accent
                    }
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: root.controller && root.controller.isManualFuelExhausted
                        ? "PROPELLANT EMPTY - MANUAL THRUST OFFLINE"
                        : "PROTOTYPE FLOW 0.02 KG/S  /  TANK 20 KG"
                    color: root.controller && root.controller.isManualFuelExhausted
                        ? Theme.danger : Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 9
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Button {
                    Layout.fillWidth: true
                    text: root.toggleButtonText
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    focusPolicy: Qt.NoFocus
                    onClicked: root.controller.toggleSimulation()
                }
                Button {
                    Layout.fillWidth: true
                    text: "STOW [X]"
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    focusPolicy: Qt.NoFocus
                    enabled: root.controller ? root.controller.isDeployed : false
                    onClicked: root.controller.stopSimulation()
                }
            }

            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: "SPACE deploys, pauses, or resumes. Hold A/D or H/L for manual thrust. X stows and resets the flight."
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 9
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.border
            }

            ComponentConditionSection {
                Layout.fillWidth: true
                theme: Theme
                entries: root.controller ? root.controller.componentConditionEntries : []
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.border
            }

            Label {
                text: "SALVAGE / CARGO"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                font.bold: true
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "CARGO MASS"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: root.controller
                            ? root.controller.cargoMassKg.toFixed(2)
                              + " / "
                              + root.controller.cargoCapacityKg.toFixed(0)
                              + " KG"
                            : "0.00 KG"
                        color: root.controller && root.controller.cargoRemainingKg <= 0.000001
                            ? Theme.warning : Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 8
                    color: Theme.background
                    border.color: Theme.border
                    border.width: 1
                    radius: 2

                    Rectangle {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: Math.max(0, parent.width * root.cargoFraction)
                        radius: 2
                        color: root.cargoFraction >= 0.999 ? Theme.warning : Theme.success
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: root.controller
                            ? "REMAINING " + root.controller.cargoRemainingKg.toFixed(2) + " KG"
                            : "REMAINING 20.00 KG"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        visible: root.controller ? root.controller.cargoMassKg > 0 : false
                        text: "UNSECURED UNTIL DOCKING"
                        color: Theme.warning
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "PROTOTYPE LIMIT 20 KG. CARGO MASS ADDS TO SATELLITE MASS AND CHANGES THRUST ACCELERATION AND FUEL USE."
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 9
                }

                Repeater {
                    model: root.controller ? root.controller.cargoMaterialEntries : []
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 6
                        Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: modelData.name
                            color: Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: 10
                        }
                        Label {
                            text: modelData.massKg.toFixed(2) + " KG"
                            color: Theme.textMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: 10
                        }
                    }
                }

                Repeater {
                    model: root.controller ? root.controller.cargoComponentEntries : []
                    delegate: ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 1
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Label {
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                text: modelData.name
                                color: Theme.accent
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                            }
                            Label {
                                text: modelData.massKg.toFixed(2) + " KG"
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: modelData.detail
                            color: Theme.textMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: 9
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    visible: root.controller ? root.controller.cargoMassKg <= 0 : true
                    wrapMode: Text.WordWrap
                    text: "NO SALVAGE ABOARD. FLY THROUGH DEBRIS TO COLLECT MATCHED MATERIALS AND COMPONENTS."
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 9
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "DEBRIS CONTACTS"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: root.controller
                            ? "RADIUS " + root.controller.captureRadiusKm.toFixed(0) + " KM (PROTOTYPE)"
                            : "RADIUS 400 KM (PROTOTYPE)"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "PASSIVE SCOOP (PROTOTYPE): ENTER THE CAPTURE ENVELOPE TO COLLECT. LARGE WRECKS NEED MULTIPLE PASSES. RECOVERY MUST FIT IN CARGO."
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 9
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    visible: root.controller ? root.controller.nearestDebrisName.length > 0 : false
                    text: root.controller && root.controller.nearestDebrisName.length > 0
                        ? "NEAREST: " + root.controller.nearestDebrisName
                          + " / " + root.controller.nearestDebrisDistanceKm.toFixed(1)
                          + " KM / " + root.controller.nearestDebrisDetail
                        : ""
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 9
                }

                Label {
                    Layout.fillWidth: true
                    visible: root.controller ? root.controller.debrisContacts.length === 0 : true
                    text: "NO ACTIVE DEBRIS CONTACTS."
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 9
                }

                Repeater {
                    model: root.controller ? root.controller.debrisContacts : []
                    delegate: ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 1
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Label {
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                text: modelData.name
                                color: modelData.isLarge ? Theme.danger : Theme.text
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                            }
                            Label {
                                text: modelData.distanceKm.toFixed(1) + " KM"
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: 9
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Label {
                                text: modelData.detail
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: 9
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                visible: modelData.isInRange
                                text: "IN ENVELOPE"
                                color: Theme.success
                                font.family: Theme.fontFamily
                                font.pixelSize: 9
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.border
            }

            Label {
                text: "PROTOTYPE TRANSFER"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                font.bold: true
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3

                Label {
                    text: "SELECTED PLAN"
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 9
                }
                Label {
                    text: root.controller
                        ? root.controller.selectedTransferName : "NONE"
                    color: root.controller && root.controller.selectedTransferAvailable
                        ? Theme.warning : Theme.danger
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                    font.bold: true
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: root.controller
                        ? root.controller.selectedTransferDescription : ""
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 9
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: root.transferEffectText
                    color: root.controller && root.controller.hasSelectedTransferPreview
                        ? Theme.text : Theme.danger
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: root.controller
                        ? "BURN " + root.controller.selectedTransferSteps.toString()
                          + " STEPS  /  " + root.controller.selectedTransferPropellantKg.toFixed(2)
                          + " KG  /  " + root.controller.selectedTransferRealSeconds.toFixed(2)
                          + " S REAL"
                        : ""
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Button {
                    Layout.fillWidth: true
                    text: "PREV ["
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    focusPolicy: Qt.NoFocus
                    enabled: root.controller
                        ? !root.controller.isTransferActive : false
                    onClicked: root.controller.selectPreviousTransfer()
                }
                Button {
                    Layout.fillWidth: true
                    text: "NEXT ]"
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    focusPolicy: Qt.NoFocus
                    enabled: root.controller
                        ? !root.controller.isTransferActive : false
                    onClicked: root.controller.selectNextTransfer()
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "TRANSFER STATE"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: root.controller
                            ? root.controller.transferState : "IDLE"
                        color: root.controller && root.controller.isTransferActive
                            ? Theme.warning
                            : (root.controller
                               && root.controller.transferState === "COMPLETED"
                               ? Theme.success : Theme.text)
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 8
                    color: Theme.background
                    border.color: Theme.border
                    border.width: 1
                    radius: 2

                    Rectangle {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: Math.max(0, parent.width * (root.controller
                            ? Math.max(0, Math.min(1, root.controller.transferProgress))
                            : 0))
                        radius: 2
                        color: Theme.warning
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Button {
                    Layout.fillWidth: true
                    text: "COMMIT [ENTER]"
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    focusPolicy: Qt.NoFocus
                    enabled: root.controller
                        ? root.controller.canCommitTransfer : false
                    onClicked: root.controller.commitSelectedTransfer()
                }
                Button {
                    Layout.fillWidth: true
                    text: "ABORT [BKSP]"
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    focusPolicy: Qt.NoFocus
                    enabled: root.controller
                        ? root.controller.isTransferActive : false
                    onClicked: root.controller.cancelTransfer()
                }
            }

            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: root.transferHintText
                color: root.controller
                    && (root.controller.isTransferActive
                        || !root.controller.selectedTransferAvailable)
                    ? Theme.warning : Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 9
            }

            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: "Prototype arc plans and engineering values only. Manual waypoint plotting, final route planning, and balance values remain deferred."
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 9
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.border
            }

            Label {
                text: "ORBITAL TELEMETRY"
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                font.bold: true
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 10
                rowSpacing: 3

                Label { text: "ORBITAL RADIUS"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
                Label {
                    Layout.alignment: Qt.AlignRight
                    text: root.controller
                        ? (root.controller.isDeployed
                           ? root.controller.orbitalRadiusKm.toFixed(2) + " KM"
                           : "7,000.00 KM (STAGED)")
                        : "OFFLINE"
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                }

                Label { text: "VELOCITY"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
                Label {
                    Layout.alignment: Qt.AlignRight
                    text: root.controller
                        ? root.controller.speedKmPerSecond.toFixed(4) + " KM/S" : ""
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                }

                Label { text: "ECCENTRICITY"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
                Label {
                    Layout.alignment: Qt.AlignRight
                    text: root.controller ? root.controller.eccentricity.toFixed(5) : "0.00000"
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                }

                Label { text: "PERIAPSIS / APOAPSIS"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
                Label {
                    Layout.alignment: Qt.AlignRight
                    text: root.controller
                        ? root.controller.periapsisDistanceKm.toFixed(1) + " / "
                          + (root.controller.hasApoapsis
                             ? root.controller.apoapsisDistanceKm.toFixed(1)
                             : "OPEN") + " KM"
                        : ""
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                }

                Label { text: "ORBITAL PERIOD"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
                Label {
                    Layout.alignment: Qt.AlignRight
                    text: root.controller
                        ? (root.controller.hasOrbitalPeriod
                           ? (root.controller.orbitalPeriodSeconds / 60).toFixed(2) + " MIN"
                           : "NOT BOUND")
                        : ""
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                }

                Label { text: "SIMULATION TIME"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
                Label {
                    Layout.alignment: Qt.AlignRight
                    text: root.controller
                        ? root.controller.simulationTimeSeconds.toFixed(1) + " S" : ""
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                }

                Label { text: "COMPLETED STEPS"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
                Label {
                    Layout.alignment: Qt.AlignRight
                    text: root.controller
                        ? root.controller.totalSteps.toString() : "0"
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                }

                Label { text: "TOTAL MASS"; color: Theme.textMuted; font.family: Theme.fontFamily; font.pixelSize: 9 }
                Label {
                    Layout.alignment: Qt.AlignRight
                    text: root.controller
                        ? root.controller.totalSatelliteMassKg.toFixed(2) + " KG" : ""
                    color: root.controller && root.controller.cargoMassKg > 0
                        ? Theme.success : Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                }
            }
        }
    }
}
