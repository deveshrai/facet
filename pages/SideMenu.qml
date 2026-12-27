import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A menu at the side. It stays in wide windows and slides in from the left in narrow ones.
ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: pages[current]

    readonly property bool wide: width >= 700
    readonly property var pages: [qsTr("Inbox"), qsTr("Sent"), qsTr("Drafts"), qsTr("Archive")]
    property int current: 0

    component PageList: ListView {
        topMargin: 16
        model: window.pages
        header: Label {
            padding: 16
            text: qsTr("My app")
            font.pixelSize: 22
            font.bold: true
        }
        delegate: ItemDelegate {
            required property string modelData
            required property int index
            width: ListView.view.width
            text: modelData
            highlighted: index === window.current
            onClicked: { window.current = index; drawer.close() }
        }
    }

    Drawer {
        id: drawer
        width: 280
        height: window.height
        interactive: !window.wide
        PageList { anchors.fill: parent }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Pane {
            visible: window.wide
            padding: 0
            Layout.preferredWidth: 240
            Layout.fillHeight: true
            PageList { anchors.fill: parent }
        }
        Page {
            Layout.fillWidth: true
            Layout.fillHeight: true
            header: ToolBar {
                RowLayout {
                    anchors.fill: parent
                    ToolButton { visible: !window.wide; text: "☰"; font.pixelSize: 18; onClicked: drawer.open() }
                    Label {
                        Layout.fillWidth: true
                        leftPadding: window.wide ? 16 : 0
                        text: window.title
                        font.pixelSize: 18
                        font.bold: true
                    }
                }
            }
            ListView {
                anchors.fill: parent
                clip: true
                model: 20
                delegate: ItemDelegate {
                    id: mail
                    required property int index
                    width: ListView.view.width
                    contentItem: Column {
                        spacing: 2
                        Label { text: qsTr("%1, message %2").arg(window.title).arg(mail.index + 1); font.bold: mail.index < 3 }
                        Label { text: qsTr("The first words of it…"); opacity: 0.6 }
                    }
                }
            }
        }
    }
}
