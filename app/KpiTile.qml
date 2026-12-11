import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes

Rectangle {
    id: root

    property string title
    property string value
    property string total: ""
    property string suffix: ""
    property real ratio: -1            // da 0 a 1 mostra l'anello; -1 lo nasconde
    property color accent: Theme.primary
    property bool alert: false         // evidenzia il riquadro (es. Critical > 0)

    readonly property real clampedRatio: Math.max(0, Math.min(1, ratio))

    implicitWidth: 220
    implicitHeight: 96
    radius: Theme.radius
    color: alert ? Theme.tint(accent) : Theme.surface
    border.width: 1
    border.color: alert ? Qt.alpha(accent, 0.45) : (Theme.dark ? "transparent" : Theme.border)

    Behavior on color {
        ColorAnimation {
            duration: 200
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        spacing: 16

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Label {
                text: root.title.toUpperCase()
                color: Theme.textMuted
                font.pixelSize: 12
                font.weight: Font.Bold
                font.letterSpacing: 0.6
            }
            RowLayout {
                spacing: 8
                Label {
                    text: root.value + (root.total !== "" ? "/" + root.total : "")
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    color: root.alert ? root.accent : Theme.text
                }
                Label {
                    text: root.suffix.toUpperCase()
                    color: Theme.textMuted
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.6
                    Layout.alignment: Qt.AlignBaseline
                }
            }
        }

        // anello di avanzamento
        Item {
            visible: root.ratio >= 0
            Layout.preferredWidth: 52
            Layout.preferredHeight: 52

            Shape {
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer

                // anello di sfondo
                ShapePath {
                    strokeColor: Theme.surfaceAlt
                    strokeWidth: 5
                    fillColor: "transparent"
                    PathAngleArc {
                        centerX: 26
                        centerY: 26
                        radiusX: 22
                        radiusY: 22
                        startAngle: 0
                        sweepAngle: 359.99
                    }
                }
                // parte piena
                ShapePath {
                    strokeColor: root.clampedRatio > 0 ? root.accent : "transparent"
                    strokeWidth: 5
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    PathAngleArc {
                        centerX: 26
                        centerY: 26
                        radiusX: 22
                        radiusY: 22
                        startAngle: -90
                        sweepAngle: Math.min(359.99, 360 * root.clampedRatio)
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                text: Math.round(root.clampedRatio * 100) + "%"
                font.pixelSize: 11
                font.weight: Font.DemiBold
                color: Theme.textMuted
            }
        }
    }
}