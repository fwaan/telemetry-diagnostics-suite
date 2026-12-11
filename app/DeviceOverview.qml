pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    required property int deviceIndex
    readonly property var device: MockData.devices.get(deviceIndex)
    readonly property var session: MockData.sessions[device.deviceId]

    signal sensorSelected(int sensorIndex)

    onSensorSelected: i => root.StackView.view.push(sensorPage, {
            deviceIndex: root.deviceIndex,
            sensorIndex: i
        })

    function viewNames(version) {
        const names = ["Overview"]
        for (let i = 0; i < device.sensors.count; ++i)
            names.push(device.sensors.get(i).sensorId)
        return names
    }

    header: ColumnLayout {
        spacing: 0

        ToolBar {
            Layout.fillWidth: true
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 8
                spacing: 12

                Label {
                    text: root.device.name
                    font.pixelSize: 20
                    font.bold: true
                }
                ToolSeparator {}
                ComboBox {
                    Layout.fillWidth: true
                    model: root.viewNames(MockData.structureVersion)
                    onActivated: i => {
                        if (i > 0) {
                            root.sensorSelected(i - 1);
                            currentIndex = 0;
                        }
                    }
                }
            }
        }
        SessionBar {
            Layout.fillWidth: true
            session: root.session
            onStopRequested: MockData.stopSession(root.device.deviceId, "Stopped by operator")
        }
    }

    ScrollView {
        anchors.fill: parent
        anchors.margins: 24

        ColumnLayout {
            spacing: 6

            Label {
                text: "Serial number: " + root.device.serial
            }
            Label {
                text: "Description: " + root.device.description
            }
            Label {
                text: "Revision: " + root.device.revision
            }
            Label {
                text: "Sensors:"
                font.bold: true
                Layout.topMargin: 12
            }

            Repeater {
                model: root.device.sensors

                delegate: ItemDelegate {
                    id: sensorDelegate
                    required property int index
                    required property string sensorId
                    required property string quantity
                    required property string unit
                    required property real minLimit
                    required property real maxLimit
                    required property real value
                    required property string status

                    Layout.leftMargin: 24
                    onClicked: root.sensorSelected(index)

                    contentItem: RowLayout {
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 10
                            Layout.preferredHeight: 10
                            radius: 5
                            color: MockData.statusColor(sensorDelegate.status)
                        }
                        Label {
                            text: sensorDelegate.sensorId + ":"
                            font.bold: true
                        }
                        Label {
                            text: MockData.statusLabel(sensorDelegate.status)
                            color: MockData.statusColor(sensorDelegate.status)
                            font.bold: true
                        }
                        Label {
                            visible: sensorDelegate.status !== "offline"
                            text: sensorDelegate.value + " " + sensorDelegate.unit + "  (min " + sensorDelegate.minLimit + " / max " + sensorDelegate.maxLimit + ")"
                        }
                        Label {
                            text: "[" + sensorDelegate.quantity.toUpperCase() + "]"
                            opacity: 0.7
                        }
                    }
                }
            }
        }
    }

    footer: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.margins: 4

            Button {
                text: "Configure new sensor  +"
                onClicked: newSensorDialog.open()
            }

            Button {
                text: "Start Session >"
                highlighted: true
                onClicked: startDialog.open()
                enabled: !root.session
            }

            Item {
                Layout.fillWidth: true
            }
            Button {
                text: "Edit device  ✎"
                onClicked: editDeviceDialog.open()
            }
        }
    }

    StartSessionDialog {
        id: startDialog
        device: root.device
        onSessionRequested: config => MockData.startSession(config)
    }

    Dialog {
        id: resultDialog
        property var sessionResult: null

        title: "Session ended"
        modal: true
        parent: Overlay.overlay
        anchors.centerIn: parent
        standardButtons: Dialog.Ok

        contentItem: ColumnLayout {
            spacing: 6
            Label {
                text: resultDialog.sessionResult ? "Outcome: " + resultDialog.sessionResult.outcome : ""
                font.bold: true
                font.pixelSize: 18
            }
            Label {
                text: resultDialog.sessionResult ? "Reason: " + resultDialog.sessionResult.reason : ""
            }
            Label {
                text: resultDialog.sessionResult ? "Duration: " + resultDialog.sessionResult.elapsedSec + " s" : ""
            }
            Label {
                text: resultDialog.sessionResult ? "Packets: " + resultDialog.sessionResult.packets : ""
            }
            Label {
                text: resultDialog.sessionResult ? "Out of limits: " + resultDialog.sessionResult.outOfLimit + " / " + resultDialog.sessionResult.samples : ""
            }
        }
    }

    Connections {
        target: MockData
        function onSessionEnded(session) {
            if (session.config.deviceId !== root.device.deviceId)
                return;
            resultDialog.sessionResult = session;
            resultDialog.open();
        }
    }

    Component {
        id: sensorPage
        SensorDetail {}
    }

    SensorFormDialog {
        id: newSensorDialog
        deviceIndex: root.deviceIndex
    }

    DeviceFormDialog {
        id: editDeviceDialog
        deviceIndex: root.deviceIndex
    }
}
