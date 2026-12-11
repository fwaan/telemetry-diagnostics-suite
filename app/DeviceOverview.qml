pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    required property int deviceIndex
    readonly property var device: MockData.devices.get(deviceIndex)
    readonly property var session: MockData.sessions[device.deviceId]

    // conteggi per i kpitiles
    property int totalCount: 0
    property int activeCount: 0
    property int okCount: 0
    property int warningCount: 0
    property int criticalCount: 0

    signal sensorSelected(int sensorIndex)
    onSensorSelected: i => root.StackView.view.push(sensorPage, {
            deviceIndex: root.deviceIndex,
            sensorIndex: i
        })

    function viewNames(version) {
        const names = ["Overview"];
        for (let i = 0; i < device.sensors.count; ++i)
            names.push(device.sensors.get(i).sensorId);
        return names;
    }

    function refreshCounts() {
        let a = 0, o = 0, w = 0, c = 0;
        const n = device.sensors.count;
        for (let i = 0; i < n; ++i) {
            const st = device.sensors.get(i).status;
            if (st !== "offline")
                a++;
            if (st === "ok")
                o++;
            else if (st === "warning")
                w++;
            else if (st === "critical")
                c++;
        }
        totalCount = n;
        activeCount = a;
        okCount = o;
        warningCount = w;
        criticalCount = c;
    }

    function ratioOf(part, whole) {
        return whole > 0 ? part / whole : 0;
    }

    Component.onCompleted: refreshCounts()

    background: Rectangle {
        color: Theme.background
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            x: 24
            width: scroll.availableWidth - 48
            spacing: 24

            // intestazione
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 24
                spacing: 12

                ColumnLayout {
                    spacing: 2
                    Label {
                        text: root.device.name
                        font.pixelSize: 26
                        font.weight: Font.DemiBold
                    }
                    Label {
                        text: root.device.deviceId + "  ·  " + root.device.description
                        color: Theme.textMuted
                    }
                }
                Item {
                    Layout.fillWidth: true
                }
                ComboBox {
                    background: Rectangle {
                        implicitHeight: 40
                        radius: 6
                        color: "transparent"
                        border.color: Theme.border
                    }
                    Layout.preferredWidth: 180
                    model: root.viewNames(MockData.structureVersion)
                    onActivated: i => {
                        if (i > 0) {
                            root.sensorSelected(i - 1);
                            currentIndex = 0;
                        }
                    }
                }
                AppButton {
                    text: "Edit device"
                    onClicked: editDeviceDialog.open()
                }
                AppButton {
                    text: "▶  Start session"
                    primary: true
                    enabled: !root.session
                    onClicked: startDialog.open()
                }
            }

            SessionBar {
                Layout.fillWidth: true
                session: root.session
                onStopRequested: MockData.stopSession(root.device.deviceId, "Stopped by operator")
            }

            // KPI(i cerchi grossi che c'erano su dashcode)
            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                KpiTile {
                    Layout.fillWidth: true
                    title: "Active sensors"
                    value: root.activeCount
                    total: root.totalCount
                    suffix: "online"
                    ratio: root.ratioOf(root.activeCount, root.totalCount)
                    accent: Theme.primary
                }
                KpiTile {
                    Layout.fillWidth: true
                    title: "OK"
                    value: root.okCount
                    total: root.activeCount
                    suffix: "active"
                    ratio: root.ratioOf(root.okCount, root.activeCount)
                    accent: Theme.ok
                }
                KpiTile {
                    Layout.fillWidth: true
                    title: "Warning"
                    value: root.warningCount
                    total: root.activeCount
                    suffix: "active"
                    ratio: root.ratioOf(root.warningCount, root.activeCount)
                    accent: Theme.warning
                    alert: root.warningCount > 0
                }
                KpiTile {
                    Layout.fillWidth: true
                    title: "Critical"
                    value: root.criticalCount
                    total: root.activeCount
                    suffix: "active"
                    ratio: root.ratioOf(root.criticalCount, root.activeCount)
                    accent: Theme.critical
                    alert: root.criticalCount > 0
                }
            }

            // sensori
            Card {
                title: "Sensors"
                Layout.fillWidth: true
                headerActions: AppButton {
                    text: "+  Add sensor"
                    onClicked: newSensorDialog.open()
                }

                GridLayout {
                    id: sensorGrid
                    Layout.fillWidth: true
                    columns: Math.max(1, Math.floor(width / 260))
                    columnSpacing: 16
                    rowSpacing: 16

                    Repeater {
                        model: root.device.sensors
                        delegate: SensorCard {
                            Layout.fillWidth: true
                            onClicked: i => root.sensorSelected(i)
                        }
                    }
                }
                Label {
                    visible: root.device.sensors.count === 0
                    text: "No sensors configured yet"
                    color: Theme.textMuted
                }
            }

            // informazioni
            Card {
                title: "Device information"
                Layout.fillWidth: true
                Layout.bottomMargin: 24

                GridLayout {
                    columns: 2
                    columnSpacing: 48
                    rowSpacing: 10
                    Label {
                        text: "Device ID"
                        color: Theme.textMuted
                    }
                    Label {
                        text: root.device.deviceId
                    }
                    Label {
                        text: "Serial number"
                        color: Theme.textMuted
                    }
                    Label {
                        text: root.device.serial
                    }
                    Label {
                        text: "Description"
                        color: Theme.textMuted
                    }
                    Label {
                        text: root.device.description
                    }
                    Label {
                        text: "Revision"
                        color: Theme.textMuted
                    }
                    Label {
                        text: root.device.revision
                    }
                    Label {
                        text: "MQTT topic"
                        color: Theme.textMuted
                    }
                    Label {
                        text: "aeromonitor/" + root.device.deviceId + "/#"
                        font.family: "Consolas"
                    }
                }
            }
        }
    }

    // popup e pagine
    StartSessionDialog {
        id: startDialog
        device: root.device
        onSessionRequested: config => MockData.startSession(config)
    }
    SensorFormDialog {
        id: newSensorDialog
        deviceIndex: root.deviceIndex
    }
    DeviceFormDialog {
        id: editDeviceDialog
        deviceIndex: root.deviceIndex
    }
    Component {
        id: sensorPage
        SensorDetail {}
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
        function onTicked() {
            root.refreshCounts();
        }
        function onSessionEnded(session) {
            if (session.config.deviceId !== root.device.deviceId)
                return;
            resultDialog.sessionResult = session;
            resultDialog.open();
        }
    }
}