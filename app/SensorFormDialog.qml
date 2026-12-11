pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root

    property int deviceIndex: -1
    property int sensorIndex: -1          // -1 = nuovo sensore
    readonly property bool editMode: sensorIndex >= 0
    readonly property var device: deviceIndex >= 0 ? MockData.devices.get(deviceIndex) : null

    readonly property var quantities: ["Temperature", "Voltage", "Current", "Vibration", "Altitude", "Pressure"]
    readonly property var defaultUnits: ["°C", "V", "A", "mm/s", "m", "bar"]

    readonly property string trimmedId: idField.text.trim()
    readonly property real minValue: parseFloat(minField.text)
    readonly property real maxValue: parseFloat(maxField.text)
    readonly property bool idTaken: !editMode && device !== null
                                    && MockData.findSensor(deviceIndex, trimmedId) >= 0
    readonly property bool limitsValid: !isNaN(minValue) && !isNaN(maxValue) && minValue < maxValue
    readonly property bool isValid: trimmedId !== "" && !idTaken
                                    && quantityBox.editText.trim() !== ""
                                    && unitField.text.trim() !== ""
                                    && limitsValid

    title: editMode ? "Edit sensor" : "Configure new sensor"
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 460

    onAboutToShow: {
        const s = editMode ? device.sensors.get(sensorIndex) : null
        idField.text = s ? s.sensorId : ""
        quantityBox.editText = s ? s.quantity : ""
        unitField.text = s ? s.unit : ""
        minField.text = s ? s.minLimit : ""
        maxField.text = s ? s.maxLimit : ""
    }

    contentItem: ColumnLayout {
        spacing: 8

        GridLayout {
            columns: 2
            columnSpacing: 12
            Layout.fillWidth: true

            Label { text: "Device" }
            Label { text: root.device ? root.device.name : ""; font.bold: true }

            Label { text: "Sensor ID *" }
            TextField {
                id: idField
                Layout.fillWidth: true
                readOnly: root.editMode
                placeholderText: "e.g. TEMP-M2"
            }

            Label { text: "Quantity *" }
            ComboBox {
                id: quantityBox
                Layout.fillWidth: true
                editable: true
                model: root.quantities
                onActivated: (i) => unitField.text = root.defaultUnits[i]
            }

            Label { text: "Unit *" }
            TextField { id: unitField; Layout.fillWidth: true }

            Label { text: "Min limit *" }
            TextField {
                id: minField
                Layout.fillWidth: true
                validator: DoubleValidator { locale: "C" }
            }

            Label { text: "Max limit *" }
            TextField {
                id: maxField
                Layout.fillWidth: true
                validator: DoubleValidator { locale: "C" }
            }
        }

        Label {
            visible: root.idTaken
            text: "A sensor with this ID already exists on this device"
            color: "#c62828"
        }
        Label {
            visible: minField.text !== "" && maxField.text !== "" && !root.limitsValid
            text: "Min limit must be lower than max limit"
            color: "#c62828"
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
            sensorId: trimmedId,
            quantity: quantityBox.editText.trim(),
            unit: unitField.text.trim(),
            minLimit: minValue,
            maxLimit: maxValue
        }
        if (editMode)
            MockData.updateSensor(deviceIndex, sensorIndex, data)
        else
            MockData.addSensor(deviceIndex, data)
    }
}