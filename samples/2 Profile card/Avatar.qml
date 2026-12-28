import QtQuick

Rectangle {
    id: avatar
    property string name: "Ada Lovelace"
    readonly property string initials: name.split(" ").map(word => word.charAt(0)).join("")

    width: 96
    height: width
    radius: width / 2
    gradient: Gradient {
        GradientStop { position: 0; color: "#35b6d6" }
        GradientStop { position: 1; color: "#7a6be0" }
    }

    Text {
        anchors.centerIn: parent
        text: avatar.initials
        color: "white"
        font.pixelSize: avatar.width * 0.38
        font.bold: true
    }
}
