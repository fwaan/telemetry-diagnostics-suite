pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Pane {
    id: root
    padding: 0

    signal deviceSelected(int index)
    signal configureDeviceRequested

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Label {
            text: "Devices"
            font.pixelSize: 18
            font.bold: true
            Layout.margins: 12
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            currentIndex: -1
            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

            model: MockData.devices

            delegate: ItemDelegate {
                id: deviceDelegate
                required property int index
                required property string deviceId
                required property string name
                required property string status

                readonly property bool matches: filterField.text === "" || deviceId.toLowerCase().includes(filterField.text.toLowerCase())

                visible: matches
                height: matches ? implicitHeight : 0
                width: ListView.view.width
                highlighted: ListView.isCurrentItem
                onClicked: {
                    list.currentIndex = index;
                    root.deviceSelected(index);
                }

                contentItem: RowLayout {
                    spacing: 10
                    Rectangle {
                        Layout.preferredWidth: 12
                        Layout.preferredHeight: 12
                        radius: 6
                        color: MockData.statusColor(deviceDelegate.status)
                    }
                    Label {
                        text: deviceDelegate.name
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }
                    Label {
                        visible: MockData.sessions[deviceDelegate.deviceId] !== undefined
                        text: "● REC"
                        color: "#c62828"
                        font.bold: true
                    }
                    Label {
                        text: "[" + MockData.statusLabel(deviceDelegate.status) + "]"
                    }
                }
            }
        }

        TextField {
            id: filterField
            Layout.fillWidth: true
            Layout.margins: 8
            placeholderText: "Filter by ID"
        }

        Button {
            text: "Configure new device  +"
            Layout.fillWidth: true
            Layout.margins: 8
            onClicked: root.configureDeviceRequested()
        }
    }
}
