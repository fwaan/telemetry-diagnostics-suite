import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    property string status: "ok"
    readonly property color statusColor: Theme.statusColor(status)

    implicitWidth: label.implicitWidth + 20
    implicitHeight: 22
    radius: height / 2
    color: Theme.tint(statusColor)

    Label {
        id: label
        anchors.centerIn: parent
        text: root.status.toUpperCase()
        color: root.statusColor
        font.pixelSize: 11
        font.weight: Font.DemiBold
        font.letterSpacing: 0.5
    }
}