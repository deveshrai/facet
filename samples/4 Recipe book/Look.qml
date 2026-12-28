pragma Singleton
import QtQuick

QtObject {
    readonly property bool dark: Application.styleHints.colorScheme === Qt.ColorScheme.Dark
    readonly property color page: dark ? "#171310" : "#fbf6ee"
    readonly property color card: dark ? "#2a231d" : "#ffffff"
    readonly property color text: dark ? "#f3e9dc" : "#3a2c20"
    readonly property color faint: dark ? "#a99a89" : "#8b7a69"
    readonly property color accent: "#c8553d"
    readonly property int margin: 16
}
