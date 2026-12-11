import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    width: 1280
    height: 800
    visible: true
    title: "AeroMonitor"

    Component {
        id: overviewPage
        DeviceOverview {}
    }

    DeviceFormDialog {
        id: newDeviceDialog
        onDeviceCreated: (index) => stack.replace(null, overviewPage, { deviceIndex: index })
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        DeviceSidebar {
            Layout.preferredWidth: 280
            Layout.fillHeight: true
            onDeviceSelected: (index) => stack.replace(null, overviewPage, { deviceIndex: index })
            onConfigureDeviceRequested: newDeviceDialog.open()
        }

        StackView {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            initialItem: Item {
                Label {
                    anchors.centerIn: parent
                    text: "Seleziona un dispositivo dall'elenco"
                    opacity: 0.6
                }
            }
        }
    }
}