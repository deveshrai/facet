import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A window with a title bar. Pages open on top of each other, and the arrow goes back.
ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: stack.currentItem?.title ?? ""

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            ToolButton {
                text: "‹"
                font.pixelSize: 22
                enabled: stack.depth > 1
                opacity: enabled ? 1 : 0
                onClicked: stack.pop()
            }
            Label {
                Layout.fillWidth: true
                text: window.title
                font.pixelSize: 18
                font.bold: true
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
            }
            ToolButton {
                text: "⋮"
                font.pixelSize: 18
                onClicked: menu.open()
                Menu {
                    id: menu
                    y: parent.height
                    MenuItem { text: qsTr("About"); onTriggered: stack.push(details, { title: qsTr("About") }) }
                }
            }
        }
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: Page {
            title: qsTr("My app")
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 16
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Hello")
                    font.pixelSize: 40
                    font.bold: true
                }
                Button {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Next page")
                    onClicked: stack.push(details, { title: qsTr("Details") })
                }
            }
        }
    }
    Component {
        id: details
        Page {
            Label { anchors.centerIn: parent; text: qsTr("Something about it") }
        }
    }
}
