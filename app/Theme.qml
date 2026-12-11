pragma Singleton
import QtQuick

QtObject {
    property bool dark: true

    // superfici
    readonly property color background: dark ? "#0f172a" : "#f1f5f9"
    readonly property color surface:    dark ? "#1e293b" : "#ffffff"
    readonly property color surfaceAlt: dark ? "#334155" : "#e2e8f0"
    readonly property color border:     dark ? "#334155" : "#e2e8f0"

    // testo
    readonly property color text:      dark ? "#f1f5f9" : "#0f172a"
    readonly property color textMuted: dark ? "#94a3b8" : "#64748b"

    // accenti
    readonly property color primary: "#4669fa"
    readonly property color cyan:    "#0ce7fa"
    readonly property color orange:  "#fb8f65"
    readonly property color purple:  "#7c5cf5"

    // stati
    readonly property color ok:       "#50c793"
    readonly property color warning:  "#f5b301"
    readonly property color critical: "#f1595c"
    readonly property color offline:  "#94a3b8"

    // misure
    readonly property int radius: 8
    readonly property int spacing: 16
    readonly property string fontFamily: "Segoe UI"

    function statusColor(st) {
        return st === "ok"       ? ok
             : st === "warning"  ? warning
             : st === "critical" ? critical
             :                     offline
    }

    // versione trasparente del colore, per gli sfondi tenui (pillole)
    function tint(c) {
        return Qt.alpha(c, dark ? 0.18 : 0.12)
    }
}