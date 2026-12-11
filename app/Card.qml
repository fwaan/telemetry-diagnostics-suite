import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property string title: ""
    default property alias content: body.data
    property alias headerActions: actions.data

    color: Theme.surface
    radius: Theme.radius
    border.color: Theme.border
    border.width: Theme.dark ? 0 : 1
    implicitHeight: layout.implicitHeight + 48

    ColumnLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            visible: root.title !== ""
            Layout.fillWidth: true
            Label {
                text: root.title
                font.pixelSize: 18
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }
            RowLayout { id: actions; spacing: 8 }
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12
        }
    }
}