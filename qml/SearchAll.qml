pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Facet

// Looks through all files of the folder.
Popup {
    id: popup
    objectName: "searchAll"
    required property Workspace work
    property var found: []
    signal picked(string name, int line)

    function show(text) {
        open()
        if (text)
            field.text = text
        look()
        field.forceActiveFocus()
        field.selectAll()
    }
    function look() { found = work.search(field.text) }

    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: 12
    width: Math.min(parent.width - 24, 760)
    height: Math.min(parent.height - 24, 620)
    modal: true
    focus: true // for Back and Escape
    padding: 14
    background: Rectangle { color: Theme.window; border.color: Theme.line; radius: 14 }
    contentItem: ColumnLayout {
        spacing: 10
        RowLayout {
            TextField {
                id: field
                Layout.fillWidth: true
                placeholderText: qsTr("Find in all files")
                color: Theme.text
                placeholderTextColor: Theme.faint
                inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                background: Rectangle { radius: 7; color: Theme.side; border.color: field.activeFocus ? Theme.accent : Theme.line }
                onTextEdited: later.restart()
                onAccepted: { later.stop(); popup.look(); if (popup.found.length) popup.pick(0) }
                Timer { id: later; interval: 200; onTriggered: popup.look() }
            }
            Tool { text: qsTr("Close"); onClicked: popup.close() }
        }
        ListView {
            id: view
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: popup.found.length
            ScrollBar.vertical: ScrollBar {}
            delegate: Tool {
                id: row
                required property int index
                readonly property var it: popup.found[index] ?? {}
                width: ListView.view.width
                implicitHeight: popup.work.mobile ? 54 : 42
                onClicked: popup.pick(index)
                contentItem: Column {
                    Text { width: parent.width; text: row.it.text ?? ""; textFormat: Text.PlainText; color: Theme.text; font.family: popup.work.font.family; elide: Text.ElideRight }
                    Text { width: parent.width; text: qsTr("%1, line %2").arg(row.it.name ?? "").arg(row.it.line ?? 0); color: Theme.faint; font.pixelSize: 11; elide: Text.ElideMiddle }
                }
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 20
                visible: view.count === 0 && field.text.trim() !== ""
                text: qsTr("Not found")
                color: Theme.faint
            }
        }
    }
    function pick(index) {
        const it = found[index]
        close()
        picked(it.name, it.line)
    }
}
