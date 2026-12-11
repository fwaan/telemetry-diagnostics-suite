pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root

    property int deviceIndex: -1          // -1 = nuovo dispositivo
    readonly property bool editMode: deviceIndex >= 0
    readonly property var device: editMode ? MockData.devices.get(deviceIndex) : null

    signal deviceCreated(int index)

    readonly property string trimmedId: idField.text.trim()
    readonly property bool idTaken: !editMode && MockData.findDevice(trimmedId) >= 0
    readonly property bool isValid: trimmedId !== "" && !idTaken && nameField.text.trim() !== ""

    title: editMode ? "Edit device" : "Configure new device"
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 560

    onAboutToShow: {
        idField.text          = editMode ? device.deviceId    : ""
        nameField.text        = editMode ? device.name        : ""
        serialField.text      = editMode ? device.serial      : ""
        descriptionField.text = editMode ? device.description : ""
        revisionField.text    = editMode ? device.revision    : ""
    }

    contentItem: ColumnLayout {
        spacing: 12

        GridLayout {
            columns: 2
            columnSpacing: 12
            Layout.fillWidth: true

            Label { text: "Device ID *" }
            TextField {
                id: idField
                Layout.fillWidth: true
                readOnly: root.editMode
                placeholderText: "e.g. DJ-02"
                validator: RegularExpressionValidator { regularExpression: /[A-Za-z0-9_-]{0,32}/ }
            }

            Label { text: "MQTT topic" }
            Label {
                text: "aeromonitor/" + (root.trimmedId !== "" ? root.trimmedId : "<id>") + "/#"
                font.family: "Consolas"
                opacity: 0.7
            }

            Label { text: "Name *" }
            TextField { id: nameField; Layout.fillWidth: true }

            Label { text: "Serial number" }
            TextField { id: serialField; Layout.fillWidth: true }

            Label { text: "Description" }
            TextField { id: descriptionField; Layout.fillWidth: true }

            Label { text: "Revision" }
            TextField { id: revisionField; Layout.fillWidth: true; placeholderText: "e.g. Rev. A" }
        }

        Label {
            visible: root.idTaken
            text: "A device with this ID already exists"
            color: "#c62828"
        }

        //solo in modifica: i sensori del dispositivo
        GroupBox {
            visible: root.editMode
            title: "Sensors"
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent

                Repeater {
                    model: root.editMode ? root.device.sensors : null

                    delegate: RowLayout {
                        id: sensorRow
                        required property int index
                        required property string sensorId
                        required property string quantity
                        required property string unit
                        Layout.fillWidth: true

                        Label { text: sensorRow.sensorId; font.bold: true; Layout.preferredWidth: 90 }
                        Label { text: sensorRow.quantity + " (" + sensorRow.unit + ")"; Layout.fillWidth: true }
                        Button {
                            text: "Edit"
                            flat: true
                            onClicked: {
                                sensorDialog.sensorIndex = sensorRow.index
                                sensorDialog.open()
                            }
                        }
                        Button {
                            text: "Remove"
                            flat: true
                            onClicked: MockData.removeSensor(root.deviceIndex, sensorRow.index)
                        }
                    }
                }

                Label {
                    visible: root.editMode && root.device.sensors.count === 0
                    text: "No sensors configured"
                    opacity: 0.6
                }
            }
        }
    }

    footer: DialogButtonBox {
        Button {
            text: "Save"
            enabled: root.isValid
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
        Button {
            text: "Cancel"
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }

    onAccepted: {
        const data = {
            deviceId: trimmedId,
            name: nameField.text.trim(),
            serial: serialField.text.trim(),
            description: descriptionField.text.trim(),
            revision: revisionField.text.trim()
        }
        if (editMode)
            MockData.updateDevice(deviceIndex, data)
        else
            deviceCreated(MockData.addDevice(data))
    }

    SensorFormDialog {
        id: sensorDialog
        deviceIndex: root.deviceIndex
    }
}