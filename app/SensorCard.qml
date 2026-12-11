pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    required property int index
    required property string sensorId
    required property string quantity
    required property string unit
    required property real minLimit
    required property real maxLimit
    required property real value
    required property string status

    signal clicked(int index)

    readonly property bool offline: status === "offline"
    readonly property real position:
        Math.max(0, Math.min(1, (value - minLimit) / (maxLimit - minLimit)))

    implicitWidth: 240
    implicitHeight: 150
    radius: Theme.radius
    color: hover.hovered ? Theme.surfaceAlt : Theme.background
    border.color: hover.hovered ? Theme.primary : Theme.border

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: root.clicked(root.index) }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            Label { text: root.sensorId; font.weight: Font.DemiBold; Layout.fillWidth: true }
            StatusChip { status: root.status }
        }
        Label { text: root.quantity; color: Theme.textMuted; font.pixelSize: 12 }
        Label {
            text: root.offline ? "—" : root.value.toFixed(1) + " " + root.unit
            font.pixelSize: 26
            font.weight: Font.DemiBold
            color: root.offline ? Theme.textMuted : Theme.text
        }

        // dove si trova il valore tra min e max
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 6
            radius: 3
            color: Theme.surfaceAlt
            Rectangle {
                visible: !root.offline
                width: parent.width * root.position
                height: parent.height
                radius: 3
                color: Theme.statusColor(root.status)
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Label { text: root.minLimit; color: Theme.textMuted; font.pixelSize: 11; Layout.fillWidth: true }
            Label { text: root.maxLimit + " " + root.unit; color: Theme.textMuted; font.pixelSize: 11 }
        }
    }
}