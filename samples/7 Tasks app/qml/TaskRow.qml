import QtQuick
import QtQuick.Controls.Material

SwipeDelegate {
    id: row
    property string task: "A task"
    property bool done: false
    signal toggleRequested()
    signal removeRequested()

    text: task
    onClicked: toggleRequested()

    contentItem: Label {
        leftPadding: 40
        text: row.task
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        font.strikeout: row.done
        opacity: row.done ? 0.5 : 1
    }
    indicator: CheckBox {
        x: 8
        anchors.verticalCenter: parent.verticalCenter
        checked: row.done
        onToggled: row.toggleRequested()
    }
    swipe.right: Rectangle {
        width: parent.width
        height: parent.height
        color: "#c0392b"
        Label {
            anchors { right: parent.right; rightMargin: 20; verticalCenter: parent.verticalCenter }
            text: "Delete"
            color: "white"
        }
    }
    swipe.onCompleted: removeRequested()
}
