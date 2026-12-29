pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import Facet

// Makes a Qt project of the pages.
Popup {
    id: popup
    objectName: "exportDialog"
    required property Workspace work
    property string lastId // of the last export, for its first words
    property string lastPlace
    property string where
    property bool named: false // the ID, by hand
    property bool project: false // the folder is part of one already
    property string wrong
    property string done // the path of what was made
    property string further // and what of it to open in Facet
    readonly property var plan: visible && page.currentText ? work.exportPlan(page.currentText, all.checked) : ({ code: [], native: [], others: [], notes: [], wrong: "" })
    signal exported(string id, string place)
    signal goThere(string path)
    signal accessNeeded() // on Android, to the shared folders

    function show() {
        const s = work.exportStart()
        wrong = ""
        done = ""
        named = false
        project = s.project
        page.model = s.pages
        page.currentIndex = Math.max(0, s.pages.indexOf(s.page))
        all.checked = s.everything
        name.text = s.name
        where = lastPlace || s.where
        id.text = work.exportId(name.text, lastId)
        open()
        if (!work.mobile)
            name.forceActiveFocus()
    }
    function make() {
        Qt.inputMethod.commit()
        if (!work.mayReadShared()) {
            accessNeeded()
            return
        }
        const r = work.exportProject(page.currentText, all.checked, name.text, id.text, where)
        wrong = r.wrong
        if (wrong)
            return
        further = r.open
        done = r.path
        exported(id.text, where)
    }

    component Field: TextField {
        id: field
        Layout.fillWidth: true
        color: Theme.text
        inputMethodHints: Qt.ImhNoPredictiveText
        background: Rectangle { radius: 7; color: Theme.side; border.color: field.activeFocus ? Theme.accent : Theme.line }
    }
    component Name: Label { color: Theme.faint; Layout.alignment: Qt.AlignVCenter }

    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: Math.max(12, (parent.height - height) / 3)
    width: Math.min(parent.width - 24, 560)
    height: Math.min(implicitHeight, parent.height - 24)
    modal: true
    focus: true // for Back and Escape
    padding: 16
    background: Rectangle { color: Theme.window; border.color: Theme.line; radius: 14 }

    FolderDialog {
        id: folders
        onAccepted: {
            const p = popup.work.pathOf(selectedFolder)
            popup.wrong = p ? "" : qsTr("Facet can write to the device's shared folders and to cards, not there")
            if (p)
                popup.where = p
        }
    }

    contentItem: ScrollView {
        id: scroll
        contentWidth: availableWidth
        ColumnLayout {
            width: scroll.availableWidth
            spacing: 12
            Label { Layout.fillWidth: true; text: popup.done ? qsTr("Exported") : qsTr("Export as a Qt project"); color: Theme.text; font.weight: Font.DemiBold; font.pixelSize: 16 }

            GridLayout {
                visible: !popup.done
                columns: popup.width > 420 ? 2 : 1
                columnSpacing: 14
                rowSpacing: popup.width > 420 ? 10 : 4
                Name { text: qsTr("Name") }
                Field {
                    id: name
                    objectName: "exportName"
                    onTextEdited: {
                        popup.wrong = ""
                        if (!popup.named)
                            id.text = popup.work.exportId(text, popup.lastId)
                    }
                }
                Name { text: qsTr("Begins with") }
                ComboBox {
                    id: page
                    Layout.fillWidth: true
                    palette { button: Theme.side; buttonText: Theme.text; window: Theme.side; windowText: Theme.text; text: Theme.text; mid: Theme.line; dark: Theme.faint; light: Theme.chosen; midlight: Theme.chosen; highlightedText: Theme.text; highlight: Theme.accent }
                    onActivated: popup.wrong = ""
                }
                Name { text: qsTr("App ID") }
                Field {
                    id: id
                    objectName: "exportId"
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhUrlCharactersOnly
                    onTextEdited: { popup.named = true; popup.wrong = "" }
                }
                Name { text: qsTr("Goes into") }
                RowLayout {
                    Layout.fillWidth: true
                    Label { Layout.fillWidth: true; text: popup.where + "/" + popup.work.exportFolder(name.text); color: Theme.text; elide: Text.ElideMiddle }
                    Tool { text: qsTr("Choose…"); onClicked: popup.work.mayReadShared() ? folders.open() : popup.accessNeeded() }
                }
            }
            CheckBox {
                id: all
                visible: !popup.done
                Layout.fillWidth: true
                text: qsTr("Everything in the folder, not only what the page uses")
                palette { base: Theme.side; text: Theme.accent; mid: Theme.line; light: Theme.side; windowText: Theme.text }
                contentItem: Text { leftPadding: all.indicator.width + 8; text: all.text; color: Theme.text; wrapMode: Text.Wrap; verticalAlignment: Text.AlignVCenter }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: Theme.faint
                text: popup.done ? popup.done
                    : popup.plan.wrong ? popup.plan.wrong
                    : qsTr("QML and JavaScript files: %1, ").arg(popup.plan.code.length) + (popup.plan.native.length ? qsTr("C++ files: %1, ").arg(popup.plan.native.length) : "")
                      + qsTr("pictures and others: %1, together %2.").arg(popup.plan.others.length).arg(popup.plan.size) + " "
                      + qsTr("Changes that aren't saved go in as you see them.")
            }
            Repeater {
                model: popup.done ? [] : popup.plan.notes.slice(0, 5).concat(popup.project ? [qsTr("This folder looks like a part of a project already. The export makes another one, with copies.")] : [])
                Label { required property string modelData; Layout.fillWidth: true; wrapMode: Text.Wrap; text: "• " + modelData; color: Theme.warn }
            }
            Label { Layout.fillWidth: true; visible: popup.wrong !== ""; text: popup.wrong; color: Theme.bad; wrapMode: Text.Wrap }
            Label {
                Layout.fillWidth: true
                visible: popup.done !== ""
                wrapMode: Text.Wrap
                color: Theme.text
                text: popup.work.mobile ? qsTr("Open its CMakeLists.txt in Quarry, choose Configure Project, and press the green arrow. To go on designing there, open %1 in Facet: what you change in the old folder doesn't reach the project.").arg(popup.further === popup.done ? qsTr("the project's folder") : qsTr("its folder qml"))
                                        : qsTr("Open its CMakeLists.txt in Qt Creator, choose Configure Project, and press the green arrow. To go on designing there, open %1 in Facet: what you change in the old folder doesn't reach the project.").arg(popup.further === popup.done ? qsTr("the project's folder") : qsTr("its folder qml"))
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Tool { visible: popup.done !== "" && !popup.work.mobile; text: Qt.platform.os === "osx" ? qsTr("Show in Finder") : qsTr("Show in Folder"); onClicked: popup.work.showInFolder(popup.done + "/CMakeLists.txt") }
                Tool { visible: popup.done !== ""; text: qsTr("Open in Facet"); onClicked: { popup.close(); popup.goThere(popup.further) } }
                Tool { text: popup.done ? qsTr("Done") : qsTr("Cancel"); strong: popup.done !== ""; onClicked: popup.close() }
                Tool { visible: !popup.done; strong: true; text: qsTr("Export"); enabled: name.text.trim() !== "" && !popup.plan.wrong; onClicked: popup.make() }
            }
        }
    }
}
