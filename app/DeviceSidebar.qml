pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property string filterText: ""
    signal deviceSelected(int index)
    signal configureDeviceRequested()

    color: Theme.surface

    // bordo a destra
    Rectangle {
        anchors.right: parent.right
        width: 1
        height: parent.height
        color: Theme.border
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

        Label {
            text: "DEVICES"
            font.pixelSize: 12
            font.weight: Font.DemiBold
            font.letterSpacing: 1
            color: Theme.textMuted
            Layout.topMargin: 8
            Layout.bottomMargin: 4
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            currentIndex: -1
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            model: MockData.devices

            delegate: ItemDelegate {
                id: deviceDelegate
                required property int index
                required property string deviceId
                required property string name
                required property string status

                readonly property bool matches:
                    root.filterText === "" ||
                    deviceId.toLowerCase().includes(root.filterText.toLowerCase())
                readonly property bool selected: ListView.isCurrentItem

                visible: matches
                height: matches ? 44 : 0
                width: ListView.view.width
                onClicked: {
                    list.currentIndex = index
                    root.deviceSelected(index)
                }

                background: Rectangle {
                    radius: 6
                    color: deviceDelegate.selected ? Theme.tint(Theme.primary)
                         : deviceDelegate.hovered ? Theme.tint(Theme.textMuted)
                         : "transparent"
                }

                contentItem: RowLayout {
                    spacing: 10
                    Rectangle {
                        Layout.preferredWidth: 8
                        Layout.preferredHeight: 8
                        radius: 4
                        color: Theme.statusColor(deviceDelegate.status)
                    }
                    Label {
                        text: deviceDelegate.name
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font.pixelSize: 14
                        font.weight: deviceDelegate.selected ? Font.DemiBold : Font.Normal
                        color: deviceDelegate.selected ? Theme.primary : Theme.text
                    }
                    Label {
                        visible: MockData.sessions[deviceDelegate.deviceId] !== undefined
                        text: "REC"
                        color: Theme.critical
                        font.pixelSize: 11
                        font.bold: true
                    }
                    StatusChip { status: deviceDelegate.status }
                }
            }
        }

        AppButton {
            text: "+  Configure new device"
            primary: true
            Layout.fillWidth: true
            onClicked: root.configureDeviceRequested()
        }
    }
}