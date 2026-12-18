import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import app.backend

ApplicationWindow {
    width: 1280
    height: 800
    visible: true
    title: "AeroMonitor"
    color: Theme.background
    font.family: Theme.fontFamily
    font.pixelSize: 14

    palette.window: Theme.background
    palette.windowText: Theme.text
    palette.base: Theme.surface
    palette.alternateBase: Theme.surfaceAlt
    palette.text: Theme.text
    palette.button: Theme.surfaceAlt
    palette.buttonText: Theme.text
    palette.highlight: Theme.primary
    palette.highlightedText: "#ffffff"
    palette.placeholderText: Theme.textMuted
    palette.mid: Theme.border
    palette.light: Theme.surfaceAlt
    palette.dark: Theme.border

    header: TopBar {
        id: topBar
    }

    Component {
        id: overviewPage
        DeviceOverview {}
    }

    DeviceFormDialog {
        id: newDeviceDialog
        onDeviceCreated: index => stack.replace(null, overviewPage, {
                deviceIndex: index
            })
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        DeviceSidebar {
            filterText: topBar.searchText
            Layout.preferredWidth: 280
            Layout.fillHeight: true
            onDeviceSelected: index => {
                const current = stack.currentItem;
                if (stack.depth === 1 && current && current.deviceIndex === index)
                    // se è già aperto non fa nulla
                    return;
                stack.replace(null, overviewPage, {
                    deviceIndex: index
                });
            }
            onConfigureDeviceRequested: newDeviceDialog.open()
        }

        StackView {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            replaceEnter: Transition {
                NumberAnimation {
                    property: "opacity"
                    from: 0
                    to: 1
                    duration: 150
                    easing.type: Easing.OutQuad
                }
            }
            replaceExit: Transition {
                NumberAnimation {
                    property: "opacity"
                    from: 1
                    to: 0
                    duration: 100
                    easing.type: Easing.InQuad
                }
            }

            ///TEST TEMPORANEO, tutto ok, da rimuovere
            initialItem: ListView {
                model: SensorModel
                spacing: 6
                delegate: Label {
                    required property string deviceId
                    required property string sensorId
                    required property real value
                    required property string status
                    text: deviceId + " / " + sensorId + ": " + value.toFixed(1) + "  " + status.toUpperCase()
                }
            }
            /*initialItem: Item {
                Label {
                    anchors.centerIn: parent
                    text: "Select a device from the list"
                    opacity: 0.6
                }
            }*/
        }
    }
}
