import QtQuick
import QtQuick.Controls

Rectangle {
    id: page
    property int count: 0
    width: 390
    height: 844
    color: count < 0 ? "#fdecea" : "white"
    Behavior on color { ColorAnimation { duration: 300 } }

    Column {
        anchors.centerIn: parent
        spacing: 24

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: page.count
            color: "#1f6f8b"
            font.pixelSize: 96
            font.bold: true
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12

            Button {
                text: "−"
                onClicked: page.count -= 1
            }
            Button {
                text: "+"
                onClicked: page.count += 1
            }
        }
    }
}
