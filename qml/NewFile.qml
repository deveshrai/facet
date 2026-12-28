pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Facet

// A new file in the folder: what it begins with, and its name.
Popup {
    id: popup
    objectName: "starters"
    required property Workspace work
    property int chosen: 0
    property bool named: false // by hand
    signal created()

    property string into // a folder in the folder

    function show(folder) {
        into = folder ?? ""
        chosen = 0
        named = false
        wrong.text = ""
        suggestName()
        open()
        if (work.mobile) // the keyboard would cover the pages
            grid.forceActiveFocus()
        else
            name.forceActiveFocus()
        name.selectAll()
    }
    function suggestName() {
        if (!named)
            name.text = work.freeName(chosen === 0 ? "Page" : work.pages[chosen].file, into)
    }
    function create() {
        Qt.inputMethod.commit()
        wrong.text = work.newFile(name.text.replace(/\.qml$/, ""), chosen, into)
        if (wrong.text)
            return
        close()
        created()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(parent.width - 24, 760)
    height: Math.min(parent.height - 24, 720)
    modal: true
    padding: 16
    background: Rectangle { color: Theme.window; border.color: Theme.line; radius: 14 }

    contentItem: ColumnLayout {
        spacing: 12
        RowLayout {
            spacing: 8
            TextField {
                id: name
                Layout.fillWidth: true
                color: Theme.text
                inputMethodHints: Qt.ImhNoPredictiveText
                selectByMouse: true
                background: Rectangle { radius: 7; color: Theme.side; border.color: name.activeFocus ? Theme.accent : Theme.line }
                onTextEdited: { popup.named = true; wrong.text = "" }
                onAccepted: popup.create()
            }
            Label { text: ".qml"; color: Theme.faint }
            Tool { text: qsTr("Cancel"); onClicked: popup.close() }
            Tool { strong: true; text: qsTr("Create"); enabled: name.text !== ""; onClicked: popup.create() }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: wrong.text ? "#ff8a80" : Theme.faint
            text: wrong.text || qsTr("Goes into %1").arg(popup.work.folder.split("/").pop() + (popup.into ? "/" + popup.into : ""))
            QtObject { id: wrong; property string text }
        }
        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            cellWidth: width / Math.max(2, Math.floor(width / 170))
            cellHeight: cellWidth * 1.45
            model: popup.work.pages
            ScrollBar.vertical: ScrollBar {}
            delegate: Item {
                id: card
                required property var modelData
                required property int index
                readonly property bool on: popup.chosen === index
                width: GridView.view.cellWidth
                height: GridView.view.cellHeight
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.name
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 5
                    radius: 10
                    color: card.on ? Theme.chosen : over.hovered ? Qt.alpha(Theme.chosen, 0.5) : "transparent"
                    border.width: 2
                    border.color: card.on ? Theme.accent : "transparent"
                    Image {
                        id: picture
                        anchors { top: parent.top; topMargin: 10; bottom: title.top; bottomMargin: 8; horizontalCenter: parent.horizontalCenter }
                        width: parent.width - 20
                        fillMode: Image.PreserveAspectFit
                        source: card.modelData.picture
                        mipmap: true
                    }
                    Label { id: title; anchors { left: parent.left; right: parent.right; margins: 10; bottom: about.top } text: card.modelData.name; color: Theme.text; font.weight: Font.DemiBold; elide: Text.ElideRight }
                    Label { id: about; anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 10 } text: card.modelData.about; color: Theme.faint; font.pixelSize: 11; wrapMode: Text.Wrap; maximumLineCount: 2; height: 28 }
                }
                HoverHandler { id: over }
                TapHandler {
                    onTapped: { popup.chosen = card.index; popup.suggestName() }
                    onDoubleTapped: popup.create()
                }
            }
        }
    }
}
