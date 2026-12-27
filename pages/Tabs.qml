import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Pages with a bar at the bottom to choose between them.
ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: qsTr("Tabs")

    StackLayout {
        anchors.fill: parent
        currentIndex: bar.currentIndex

        Page {
            ListView {
                anchors.fill: parent
                topMargin: 12
                clip: true
                model: 12
                header: Heading { text: qsTr("Home") }
                delegate: ItemDelegate {
                    required property int index
                    width: ListView.view.width
                    text: qsTr("Entry %1").arg(index + 1)
                }
            }
        }
        Page {
            ColumnLayout {
                width: parent.width
                Heading { text: qsTr("Search"); Layout.topMargin: 12 }
                TextField {
                    Layout.fillWidth: true
                    Layout.margins: 16
                    placeholderText: qsTr("What are you looking for?")
                }
            }
        }
        Page {
            Column {
                width: parent.width
                topPadding: 12
                Heading { text: qsTr("Profile") }
                SwitchDelegate { width: parent.width; text: qsTr("Notifications"); checked: true }
                SwitchDelegate { width: parent.width; text: qsTr("Use mobile data") }
            }
        }
    }

    footer: TabBar {
        id: bar
        background: Rectangle {
            color: window.color
            Rectangle { width: parent.width; height: 1; color: "#30808080" }
        }
        Repeater {
            model: [{ sign: "⌂", name: qsTr("Home") }, { sign: "⌕", name: qsTr("Search") }, { sign: "☺", name: qsTr("Profile") }]
            TabButton {
                id: tab
                required property var modelData
                height: 60
                background: null
                contentItem: Column {
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: tab.modelData.sign
                        font.pixelSize: 22
                        opacity: tab.checked ? 1 : 0.5
                    }
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: tab.modelData.name
                        font.pixelSize: 12
                        font.bold: tab.checked
                        opacity: tab.checked ? 1 : 0.5
                    }
                }
            }
        }
    }

    component Heading: Label {
        padding: 16
        font.pixelSize: 30
        font.bold: true
    }
}
