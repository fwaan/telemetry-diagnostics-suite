import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var session: null
    signal stopRequested()

    visible: !!session
    implicitHeight: visible ? 44 : 0
    color: Theme.tint(Theme.primary)
    radius: Theme.radius

    function fmt(sec) {
        const m = Math.floor(sec / 60)
        const s = sec % 60
        return m + ":" + (s < 10 ? "0" : "") + s
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 8
        spacing: 20
        visible: !!root.session

        Label { text: "● REC"; color: Theme.critical; font.bold: true }
        Label { text: root.session ? "Operator: " + root.session.config.operator : "" }
        Label {
            text: !root.session ? "" :
                                  "Elapsed: " + root.fmt(root.session.elapsedSec) +
                                  (root.session.config.termination.durationMin !== null
                                   ? " / " + root.session.config.termination.durationMin + ":00" : "")
        }
        Label { text: root.session ? "Packets: " + root.session.packets : "" }
        Label { text: root.session ? "Out of limits: " + root.session.outOfLimit : "" }
        Item { Layout.fillWidth: true }
        Button { text: "Stop session ■"; onClicked: root.stopRequested() }
    }
}