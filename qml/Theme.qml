pragma Singleton
import QtQuick

QtObject {
    readonly property bool dark: Application.styleHints.colorScheme !== Qt.ColorScheme.Light
    readonly property color window: dark ? "#12181f" : "#f3f5f7"
    readonly property color side: dark ? "#0e131a" : "#e9ecf0"
    readonly property color page: "#0b0f14" // the text's colors are made for a dark page
    readonly property color line: dark ? "#222c37" : "#d3d9e0"
    readonly property color text: dark ? "#e3e8ee" : "#1b2229"
    readonly property color faint: dark ? "#8593a1" : "#66727e"
    readonly property color chosen: dark ? "#1f2b37" : "#d5dee7"
    readonly property color accent: "#4fb8d8"
    readonly property color note: dark ? "#40351b" : "#ffecc4" // it runs, but something went wrong
    readonly property color wrong: dark ? "#4a2226" : "#ffd9d6"
    readonly property color bad: dark ? "#ff8a80" : "#b3261e" // texts about what is wrong
    readonly property color warn: dark ? "#ffcc80" : "#8a5300"
}
