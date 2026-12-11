pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtGraphs

Page {
    id: root

    required property int deviceIndex
    required property int sensorIndex

    readonly property var device: MockData.devices.get(deviceIndex)
    readonly property var sensor: device.sensors.get(sensorIndex)

    readonly property real minLimit: sensor.minLimit
    readonly property real maxLimit: sensor.maxLimit
    readonly property real limitRange: maxLimit - minLimit
    readonly property int windowSec: 60
    readonly property int staleAfterMs: 3000

    // stato attuale
    property real currentValue: sensor.value
    property string currentStatus: sensor.status
    property var lastUpdate: null
    property real now: Date.now()
    readonly property bool isStale: lastUpdate === null
                                    || now - lastUpdate.getTime() > staleAfterMs
    property int elapsedSec: 0

    // statistiche (algoritmo di Welford per evitare di salvare l'intero storico)
    property int sampleCount: 0
    property real mean: 0
    property real m2: 0
    property real minSeen: 0
    property real maxSeen: 0
    property int outOfLimit: 0
    property bool wasOut: false
    readonly property real stdDev: sampleCount > 1 ? Math.sqrt(m2 / (sampleCount - 1)) : 0

    ListModel { id: events }

    function addSample() {
        const s = device.sensors.get(sensorIndex)
        currentStatus = s.status
        elapsedSec += 1
        if (!s.online) return          // nessuna misura nuova: il dato invecchia

        const v = s.value
        currentValue = v
        lastUpdate = new Date()

        // grafico
        valueSeries.append(elapsedSec, v)
        if (valueSeries.count > windowSec * 2) valueSeries.remove(0)
        axisX.min = Math.max(0, elapsedSec - windowSec)
        axisX.max = Math.max(windowSec, elapsedSec)
        updateLimitLines()

        // statistiche
        sampleCount += 1
        const delta = v - mean
        mean += delta / sampleCount
        m2 += delta * (v - mean)
        minSeen = sampleCount === 1 ? v : Math.min(minSeen, v)
        maxSeen = sampleCount === 1 ? v : Math.max(maxSeen, v)

        // fuori soglia ed eventi
        const out = v < minLimit || v > maxLimit
        if (out) outOfLimit += 1
        if (out && !wasOut)
            events.insert(0, {
                time: Qt.formatTime(lastUpdate, "hh:mm:ss"),
                value: v,
                kind: v > maxLimit ? "Above max" : "Below min"
            })
        wasOut = out
    }

    function updateLimitLines() {
        maxLine.clear()
        maxLine.append(axisX.min, maxLimit)
        maxLine.append(axisX.max, maxLimit)
        minLine.clear()
        minLine.append(axisX.min, minLimit)
        minLine.append(axisX.max, minLimit)
    }

    Component.onCompleted: updateLimitLines()

    Connections {
        target: MockData
        function onTicked() { root.addSample() }
    }

    Timer {
        interval: 500
        running: true
        repeat: true
        onTriggered: root.now = Date.now()
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 16
            spacing: 12

            ToolButton {
                text: "← Back"
                onClicked: root.StackView.view.pop()
            }
            Label {
                text: root.device.name + "  ›  " + root.sensor.sensorId
                font.pixelSize: 20
                font.bold: true
            }
            Label {
                text: "[" + root.sensor.quantity.toUpperCase() + "]"
                opacity: 0.7
            }
            Item { Layout.fillWidth: true }
            Label {
                text: root.currentStatus === "offline" ? "OFFLINE"
                      : root.isStale ? "STALE"
                      : MockData.statusLabel(root.currentStatus)
                color: root.isStale ? MockData.statusColor("offline")
                                    : MockData.statusColor(root.currentStatus)
                font.bold: true
                font.pixelSize: 16
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // valore attuale
        RowLayout {
            spacing: 24
            Label {
                text: root.currentValue.toFixed(1) + " " + root.sensor.unit
                font.pixelSize: 36
                font.bold: true
                color: root.isStale ? "#9e9e9e" : MockData.statusColor(root.currentStatus)
            }
            ColumnLayout {
                spacing: 2
                Label {
                    text: "Limits: min " + root.minLimit + " / max " + root.maxLimit + " " + root.sensor.unit
                }
                Label {
                    text: "Position in range: "
                          + (root.limitRange > 0
                             ? ((root.currentValue - root.minLimit) / root.limitRange * 100).toFixed(0)
                             : "-") + " %"
                }
                Label {
                    text: root.lastUpdate === null
                          ? "No data received yet"
                          : (root.isStale ? "STALE · " : "")
                            + "Last update: " + Qt.formatTime(root.lastUpdate, "hh:mm:ss")
                            + " (" + ((root.now - root.lastUpdate.getTime()) / 1000).toFixed(1) + " s ago)"
                    font.bold: root.isStale
                }
            }
        }

        // grafico
        GraphsView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 250

            axisX: ValueAxis {
                id: axisX
                min: 0
                max: root.windowSec
                tickInterval: 10
            }
            axisY: ValueAxis {
                min: root.minLimit - root.limitRange * 0.25
                max: root.maxLimit + root.limitRange * 0.25
            }

            LineSeries { id: valueSeries; color: "#1565c0"; width: 2 }
            LineSeries { id: maxLine;     color: "#c62828"; width: 1 }
            LineSeries { id: minLine;     color: "#c62828"; width: 1 }
        }

        // statistiche ed eventi
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 200
            spacing: 12

            GroupBox {
                title: "Statistics (since page opened)"
                Layout.fillHeight: true
                Layout.preferredWidth: 320

                GridLayout {
                    columns: 2
                    columnSpacing: 24

                    Label { text: "Samples" }
                    Label { text: root.sampleCount }
                    Label { text: "Min" }
                    Label { text: root.sampleCount ? root.minSeen.toFixed(2) : "-" }
                    Label { text: "Max" }
                    Label { text: root.sampleCount ? root.maxSeen.toFixed(2) : "-" }
                    Label { text: "Mean" }
                    Label { text: root.sampleCount ? root.mean.toFixed(2) : "-" }
                    Label { text: "Std deviation" }
                    Label { text: root.sampleCount > 1 ? root.stdDev.toFixed(2) : "-" }
                    Label { text: "Out of limits" }
                    Label {
                        text: root.outOfLimit + " ("
                              + (root.sampleCount ? (root.outOfLimit / root.sampleCount * 100).toFixed(1) : "0")
                              + " %)"
                    }
                }
            }

            GroupBox {
                title: "Events"
                Layout.fillWidth: true
                Layout.fillHeight: true

                Item {
                    anchors.fill: parent

                    ListView {
                        anchors.fill: parent
                        clip: true
                        model: events
                        ScrollBar.vertical: ScrollBar {}

                        delegate: Label {
                            required property string time
                            required property real value
                            required property string kind
                            text: time + "    " + kind + "    " + value.toFixed(1) + " " + root.sensor.unit
                            color: "#c62828"
                        }
                    }
                    Label {
                        anchors.centerIn: parent
                        visible: events.count === 0
                        text: "No events"
                        opacity: 0.6
                    }
                }
            }
        }
    }
}