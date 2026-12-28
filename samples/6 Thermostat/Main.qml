import QtQuick

Rectangle {
    id: page
    property real wanted: 21.5
    width: 390
    height: 844
    color: "#12181f"

    Gauge {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 60
        value: page.wanted
        color: page.wanted < 18 ? "#4fb8d8" : page.wanted < 24 ? "#ffb14c" : "#ff6b4c"
        onMoved: value => page.wanted = value
        Behavior on color { ColorAnimation { duration: 250 } }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 16 }
        height: 220
        radius: 20
        color: "#1b232c"

        Text {
            x: 20
            y: 16
            text: "Last 24 hours"
            color: "#8593a1"
            font.pixelSize: 14
        }
        Curve {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 20 }
        }
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 360
        spacing: 12

        component Preset: Rectangle {
            id: preset
            property string text
            property real degrees
            width: 100
            height: 40
            radius: 20
            color: page.wanted === degrees ? "#2f6f86" : "#1f2b37"
            Text { anchors.centerIn: parent; text: preset.text; color: "white"; font.pixelSize: 14 }
            TapHandler { onTapped: page.wanted = preset.degrees }
        }

        Preset { text: "Night"; degrees: 17 }
        Preset { text: "Day"; degrees: 21.5 }
        Preset { text: "Cozy"; degrees: 24 }
    }
}
