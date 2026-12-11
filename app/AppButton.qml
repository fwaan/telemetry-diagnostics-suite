import QtQuick
import QtQuick.Controls

Button {
    id: root

    property bool primary: false

    leftPadding: 16
    rightPadding: 16
    topPadding: 9
    bottomPadding: 9
    font.pixelSize: 14
    font.weight: Font.Medium

    contentItem: Label {
        text: root.text
        font: root.font
        color: root.primary ? "white" : Theme.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 6
        opacity: root.enabled ? 1 : 0.45
        border.width: root.primary ? 0 : 1
        border.color: Theme.border
        color: root.primary
               ? (root.down ? Qt.darker(Theme.primary, 1.15)
                  : root.hovered ? Qt.lighter(Theme.primary, 1.1) : Theme.primary)
               : (root.down ? Theme.surfaceAlt
                  : root.hovered ? Theme.tint(Theme.textMuted) : "transparent")
    }
}