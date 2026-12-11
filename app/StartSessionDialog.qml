pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root

    component AbortRow: RowLayout {
        id: abortRow
        required property string sensorId
        required property string unit
        required property real minLimit
        required property real maxLimit

        property alias abortMin: minField.text
        property alias abortMax: maxField.text

        Label {
            text: abortRow.sensorId
            Layout.preferredWidth: 90
            font.bold: true
        }
        Label {
            text: "below"
        }
        TextField {
            id: minField
            Layout.preferredWidth: 80
            text: abortRow.minLimit - (abortRow.maxLimit - abortRow.minLimit) * 0.5
            validator: DoubleValidator {
                locale: "C"
            }
        }
        Label {
            text: "or above"
        }
        TextField {
            id: maxField
            Layout.preferredWidth: 80
            text: abortRow.maxLimit + (abortRow.maxLimit - abortRow.minLimit) * 0.5
            validator: DoubleValidator {
                locale: "C"
            }
        }
        Label {
            text: abortRow.unit
        }
    }

    property var device: null

    signal sessionRequested(var config)

    title: "Start test session"
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 560

    readonly property bool isValid: operatorField.text.trim() !== "" && (byTime.checked || byPackets.checked || byGap.checked || byAbort.checked)

    contentItem: ColumnLayout {
        spacing: 12

        //General
        GridLayout {
            columns: 2
            Layout.fillWidth: true
            Label {
                text: "Device"
            }
            Label {
                text: root.device ? root.device.name + " (" + root.device.deviceId + ")" : ""
            }
            Label {
                text: "Operator"
            }
            TextField {
                id: operatorField
                Layout.fillWidth: true
                placeholderText: "Name Surname"
            }
        }

        //Termination
        GroupBox {
            title: "Termination criteria (the session stops at the first one reached)"
            Layout.fillWidth: true

            GridLayout {
                anchors.fill: parent
                columns: 4

                CheckBox {
                    id: byTime
                    text: "Time limit"
                    checked: true
                }
                SpinBox {
                    id: durationBox
                    from: 1
                    to: 1440
                    value: 30
                    editable: true
                    enabled: byTime.checked
                }
                Label {
                    text: "minutes"
                }
                Item {}

                CheckBox {
                    id: byPackets
                    text: "Packet count"
                }
                SpinBox {
                    id: packetsBox
                    from: 1
                    to: 1000000
                    value: 1000
                    stepSize: 100
                    editable: true
                    enabled: byPackets.checked
                }
                Label {
                    text: "packets"
                }
                ComboBox {
                    id: packetsScope
                    model: ["in total", "per sensor"]
                    enabled: byPackets.checked
                    Layout.fillWidth: true
                }

                CheckBox {
                    id: byGap
                    text: "Max gap between packets"
                }
                SpinBox {
                    id: gapBox
                    from: 1
                    to: 600
                    value: 5
                    editable: true
                    enabled: byGap.checked
                }
                Label {
                    text: "seconds"
                }
                ComboBox {
                    id: gapScope
                    model: ["on the device", "on any sensor"]
                    enabled: byGap.checked
                    Layout.fillWidth: true
                }

                CheckBox {
                    id: byAbort
                    text: "Abort thresholds"
                    Layout.columnSpan: 4
                }

                Label {
                    Layout.columnSpan: 4
                    Layout.fillWidth: true
                    visible: byPackets.checked && packetsScope.currentIndex === 1 && !byTime.checked && !byGap.checked
                    text: "⚠ If a sensor stops transmitting, the session may never end. " + "Consider adding a time limit or a max gap."
                    wrapMode: Text.WordWrap
                    color: "#b26a00"
                }
            }
        }

        //Abort thresholds per sensore
        GroupBox {
            title: "Abort thresholds"
            visible: byAbort.checked
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent

                Repeater {
                    id: abortRepeater
                    model: root.device ? root.device.sensors : null

                    delegate: AbortRow {}
                }
            }
        }
    }

    footer: DialogButtonBox {
        Button {
            text: "Start"
            enabled: root.isValid
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
        Button {
            text: "Cancel"
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }

    onAccepted: {
        const abort = [];
        if (byAbort.checked) {
            for (let i = 0; i < abortRepeater.count; ++i) {
                const row = abortRepeater.itemAt(i) as AbortRow;
                abort.push({
                    sensorId: row.sensorId,
                    min: parseFloat(row.abortMin),
                    max: parseFloat(row.abortMax)
                });
            }
        }
        root.sessionRequested({
            deviceId: root.device.deviceId,
            operator: operatorField.text.trim(),
            termination: {
                durationMin: byTime.checked ? durationBox.value : null,
                packetCount: byPackets.checked ? packetsBox.value : null,
                packetScope: packetsScope.currentIndex === 0 ? "device" : "sensor",
                maxGapSec: byGap.checked ? gapBox.value : null,
                gapScope: gapScope.currentIndex === 0 ? "device" : "sensor",
                abortThresholds: abort
            }
        });
    }
}
