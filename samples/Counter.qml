import QtQuick
import QtQuick.Controls

// Change a color or a text here and watch the preview. Press + a few times first: the number stays.
Rectangle {
    id: page
    property int count: 0
    width: 360
    height: 640
    color: "#12181d"

    Column {
        anchors.centerIn: parent
        spacing: 24

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: page.count
            color: "#4fd1c5"
            font.pixelSize: 96
            font.bold: true
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "+"
            onClicked: page.count += 1
        }
    }
}
