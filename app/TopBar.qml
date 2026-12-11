pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Effects

Rectangle {
    id: root

    property alias searchText: searchField.text

    implicitHeight: 64
    color: Theme.surface

    // linea di separazione in basso
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.border
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 16

        // logo con angoli arrotondati
        Item {
            Layout.preferredWidth: 36
            Layout.preferredHeight: 36

            Image {
                id: logoImage
                anchors.fill: parent
                source: "logo.svg"
                sourceSize: Qt.size(72, 72)
                smooth: true
                visible: false
            }

            Rectangle {
                id: logoMask
                anchors.fill: parent
                radius: 9
                visible: false
                layer.enabled: true
            }

            MultiEffect {
                anchors.fill: parent
                source: logoImage
                maskEnabled: true
                maskSource: logoMask
                maskThresholdMin: 0.5
                maskSpreadAtMin: 1.0
            }
        }

        Label {
            text: "AeroMonitor"
            font.pixelSize: 20
            font.bold: true
            Layout.preferredWidth: 200
        }

        TextField {
            id: searchField
            Layout.preferredWidth: 320
            placeholderText: "Search devices by ID..."
        }

        Item { Layout.fillWidth: true }

        // stato del broker (RF04)
        RowLayout {
            spacing: 6
            Rectangle {
                Layout.preferredWidth: 8
                Layout.preferredHeight: 8
                radius: 4
                color: MockData.brokerConnected ? Theme.ok : Theme.critical
            }
            Label {
                text: MockData.brokerConnected ? "Broker connected" : "Broker disconnected"
                color: Theme.textMuted
            }
        }

        RoundButton {
            text: Theme.dark ? "☀" : "☾"
            font.pixelSize: 18
            flat: true
            onClicked: Theme.dark = !Theme.dark
            ToolTip.visible: hovered
            ToolTip.text: Theme.dark ? "Light mode" : "Dark mode"
        }
    }
}