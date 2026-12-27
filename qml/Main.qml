pragma ComponentBehavior: Bound
import QtCore
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import Facet

ApplicationWindow {
    id: window

    readonly property bool mobile: Qt.platform.os === "android"
    // Sizes in the units Qt Quick uses, so a phone is as large here as its apps think it is.
    readonly property var sizes: [
        { name: qsTr("Phone"), w: 390, h: 844 }, { name: qsTr("Tablet"), w: 1024, h: 768 },
        { name: qsTr("Window"), w: 0, h: 0 }]
    property alias work: work
    property alias editor: editor
    property bool sure: false // to close with changes that aren't saved

    width: 900
    height: 760
    minimumWidth: 480
    minimumHeight: 320
    visible: true
    title: (work.current ? (work.current.modified ? "• " : "") + work.current.name + " – " : "") + "Facet"
    color: Theme.window

    Settings {
        id: settings
        property string last
        property int size: 0
        property int scheme: 0
        property real textSize: 0
    }

    // The preview goes beside this window, on the side with room.
    function preview(file) {
        const s = sizes[settings.size]
        const w = s.w || 480, h = s.h || Math.min(height, 760)
        const right = x + width + 8, left = x - w - 8
        const end = Screen.virtualX + Screen.width
        const at = right + w <= end || left < Screen.virtualX ? Math.min(right, end - w) : left
        work.preview(file ?? null, Qt.rect(at, y, w, h))
    }
    function look() {
        const s = sizes[settings.size]
        work.look(s.w, s.h, settings.scheme)
    }
    function start(url) {
        if (!work.open(url))
            return
        settings.last = url
        preview(work.current)
    }
    function closeFile(file) {
        if (!file.modified) {
            work.close(file)
            return
        }
        unsaved.file = file
        unsaved.open()
    }
    function select(from, to) {
        editor.select(from, to)
        editor.forceActiveFocus()
    }
    function findNext(back) {
        const at = work.find(what.text, back ? editor.selectionStart : editor.selectionEnd, back)
        if (at >= 0)
            editor.select(at, at + what.text.length)
        missing.visible = at < 0 && what.text !== ""
    }

    Workspace {
        id: work
        editor: editor.textDocument
        textSize: settings.textSize
        onCurrentChanged: cursor => { editor.cursorPosition = Math.min(cursor, editor.length); editor.forceActiveFocus() }
        onLoadedAgain: again.restart()
    }
    Timer { id: again; interval: 4000 }

    Component.onCompleted: {
        look()
        const given = Application.arguments.slice(1).find(a => !a.startsWith("-"))
        if (given)
            start("file://" + given)
        else if (settings.last && work.open(settings.last))
            preview(work.current)
        if (!work.current) {
            work.openSample()
            preview(work.current)
        }
        if (mobile)
            work.stopPreview() // it would cover the editor before anyone asked for it
    }

    onClosing: close => {
        if (work.modified && !sure) {
            close.accepted = false
            unsaved.file = null
            unsaved.open()
        } else {
            work.stopPreview()
            Qt.callLater(Qt.quit)
        }
    }

    MessageDialog {
        id: unsaved
        property File file: null // null: all of them, on closing the window
        text: file ? qsTr("Save the changes to %1?").arg(file.name) : qsTr("Save your changes?")
        informativeText: file ? "" : work.files.filter(f => f.modified).map(f => f.name).join(", ")
        buttons: MessageDialog.Save | MessageDialog.Discard | MessageDialog.Cancel
        onButtonClicked: (button, role) => {
            if (button === MessageDialog.Cancel || (button === MessageDialog.Save && !(file ? work.save(file) : work.saveAll())))
                return
            if (file) {
                work.close(file)
            } else {
                window.sure = true
                window.close()
            }
        }
    }
    FileDialog {
        id: fileDialog
        nameFilters: [qsTr("QML files (*.qml)"), qsTr("JavaScript files (*.js *.mjs)")]
        onAccepted: window.start(selectedFile)
    }
    FolderDialog { id: folderDialog; onAccepted: window.start(selectedFolder) }

    menuBar: window.mobile ? null : menus
    MenuBar {
        id: menus
        visible: !window.mobile
        Menu {
            title: qsTr("File")
            Action { text: qsTr("Open…"); shortcut: StandardKey.Open; onTriggered: fileDialog.open() }
            Action { text: qsTr("Open Folder…"); shortcut: "Ctrl+Shift+O"; onTriggered: folderDialog.open() }
            MenuSeparator {}
            Action { text: qsTr("Save"); shortcut: StandardKey.Save; enabled: work.current?.modified ?? false; onTriggered: work.save(work.current) }
            Action { text: qsTr("Save All"); shortcut: "Ctrl+Alt+S"; enabled: work.modified; onTriggered: work.saveAll() }
            Action { text: qsTr("Close File"); shortcut: StandardKey.Close; enabled: !!work.current; onTriggered: window.closeFile(work.current) }
        }
        Menu {
            title: qsTr("Edit")
            Action { text: qsTr("Undo"); shortcut: StandardKey.Undo; enabled: editor.canUndo; onTriggered: editor.undo() }
            Action { text: qsTr("Redo"); shortcut: StandardKey.Redo; enabled: editor.canRedo; onTriggered: editor.redo() }
            MenuSeparator {}
            Action { text: qsTr("Find…"); shortcut: StandardKey.Find; onTriggered: finder.show() }
            Action { text: qsTr("Find Next"); shortcut: StandardKey.FindNext; onTriggered: window.findNext(false) }
            Action { text: qsTr("Find Previous"); shortcut: StandardKey.FindPrevious; onTriggered: window.findNext(true) }
            MenuSeparator {}
            Action { text: qsTr("Comment"); shortcut: "Ctrl+/"; enabled: !!work.current; onTriggered: work.toggleComment(editor.selectionStart, editor.selectionEnd) }
        }
        Menu {
            title: qsTr("View")
            Action { text: qsTr("Larger Text"); shortcut: StandardKey.ZoomIn; onTriggered: settings.textSize = Math.min(settings.textSize + 1, 20) }
            Action { text: qsTr("Smaller Text"); shortcut: StandardKey.ZoomOut; onTriggered: settings.textSize = Math.max(settings.textSize - 1, -5) }
        }
        Menu {
            title: qsTr("Preview")
            Action { text: qsTr("Preview This File"); shortcut: "Ctrl+R"; enabled: !!work.current; onTriggered: window.preview(work.current) }
            Action { text: qsTr("Start Again"); shortcut: "Ctrl+Shift+R"; onTriggered: window.preview() }
            Action { text: qsTr("Stop"); enabled: work.running; onTriggered: work.stopPreview() }
            Action { text: qsTr("Go to Problem"); shortcut: "Ctrl+E"; enabled: work.problemLine > 0; onTriggered: status.go() }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.topMargin: parent.SafeArea.margins.top
        anchors.leftMargin: parent.SafeArea.margins.left
        anchors.rightMargin: parent.SafeArea.margins.right
        anchors.bottomMargin: parent.SafeArea.margins.bottom
        spacing: 0

        // The folder's files
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 200
            visible: window.width >= 720 && work.names.length > 0
            color: Theme.side
            ColumnLayout {
                anchors.fill: parent
                spacing: 0
                Label {
                    Layout.fillWidth: true
                    Layout.margins: 12
                    Layout.bottomMargin: 6
                    text: work.folder.split("/").pop()
                    color: Theme.faint
                    font.weight: Font.DemiBold
                    elide: Text.ElideMiddle
                }
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    leftMargin: 6
                    model: work.names
                    ScrollBar.vertical: ScrollBar {}
                    delegate: Tool {
                        id: entry
                        required property string modelData
                        readonly property string path: work.folder + "/" + modelData
                        width: ListView.view.width - 12
                        text: modelData
                        checked: work.current?.path === path
                        contentItem: RowLayout {
                            Label {
                                Layout.fillWidth: true
                                text: entry.text
                                color: Theme.text
                                elide: Text.ElideLeft
                            }
                            Rectangle { // the one in the preview
                                visible: work.running && work.previewed === entry.path
                                implicitWidth: 7; implicitHeight: 7; radius: 4
                                color: Theme.accent
                            }
                        }
                        onClicked: work.openName(modelData)
                    }
                }
            }
        }

        ColumnLayout {
            spacing: 0

            // Open files, and what to do with the preview
            RowLayout {
                Layout.fillWidth: true
                Layout.margins: 6
                spacing: 6
                ListView {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    orientation: ListView.Horizontal
                    clip: true
                    spacing: 2
                    model: work.files
                    delegate: Tool {
                        id: tab
                        required property File modelData
                        checked: work.current === modelData
                        height: 32
                        text: modelData?.name ?? ""
                        rightPadding: 28
                        onClicked: work.show(modelData)
                        Tool {
                            anchors { right: parent.right; rightMargin: 3; verticalCenter: parent.verticalCenter }
                            padding: 2; leftPadding: 5; rightPadding: 5
                            text: tab.modelData?.modified && !hovered ? "•" : "×"
                            onClicked: window.closeFile(tab.modelData)
                        }
                    }
                }
                Row {
                    visible: !window.mobile
                    Repeater {
                        model: window.sizes
                        delegate: Tool {
                            required property var modelData
                            required property int index
                            text: modelData.name
                            checked: settings.size === index
                            onClicked: { settings.size = index; window.look() }
                        }
                    }
                }
                Tool {
                    text: [qsTr("Auto"), qsTr("Light"), qsTr("Dark")][settings.scheme]
                    onClicked: { settings.scheme = (settings.scheme + 1) % 3; window.look() }
                    ToolTip.visible: hovered
                    ToolTip.delay: 600
                    ToolTip.text: qsTr("Light or dark, in the preview")
                }
                Tool {
                    strong: !work.running || work.previewed !== work.current?.path
                    text: work.running && !strong ? qsTr("Stop") : qsTr("Preview")
                    enabled: !!work.current
                    onClicked: strong ? window.preview(work.current) : work.stopPreview()
                }
            }

            RowLayout {
                id: finder
                function show() {
                    visible = true
                    if (editor.selectedText && !editor.selectedText.includes(" "))
                        what.text = editor.selectedText
                    what.selectAll()
                    what.forceActiveFocus()
                }
                visible: false
                Layout.fillWidth: true
                Layout.margins: 6
                Layout.topMargin: 0
                TextField {
                    id: what
                    Layout.fillWidth: true
                    placeholderText: qsTr("Find")
                    color: Theme.text
                    placeholderTextColor: Theme.faint
                    background: Rectangle { radius: 7; color: Theme.side; border.color: what.activeFocus ? Theme.accent : Theme.line }
                    onTextEdited: { editor.deselect(); window.findNext(false) }
                    Keys.onReturnPressed: e => window.findNext(e.modifiers & Qt.ShiftModifier)
                    Keys.onEscapePressed: { finder.visible = false; editor.forceActiveFocus() }
                }
                Label { id: missing; visible: false; text: qsTr("Not found"); color: Theme.faint }
                Tool { text: qsTr("Done"); onClicked: { finder.visible = false; editor.forceActiveFocus() } }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.page

                ScrollView {
                    id: scroll
                    anchors.fill: parent
                    clip: true

                    TextArea {
                        id: editor
                        enabled: !!work.current
                        font: work.font
                        color: "#e3e8ee"
                        selectionColor: "#2b5f73"
                        selectedTextColor: "#ffffff"
                        wrapMode: TextEdit.NoWrap
                        textFormat: TextEdit.PlainText
                        persistentSelection: true
                        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                        leftPadding: numbers.width + 22
                        topPadding: 8
                        bottomPadding: 8
                        background: null
                        onCursorPositionChanged: work.rememberCursor(cursorPosition)
                        Keys.onPressed: e => {
                            const some = selectionEnd > selectionStart
                            if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter) {
                                cursorPosition = work.newLine(selectionStart, selectionEnd)
                            } else if (e.key === Qt.Key_Backtab || (e.key === Qt.Key_Tab && some)) {
                                work.indent(selectionStart, selectionEnd, e.key === Qt.Key_Backtab)
                            } else if (e.key === Qt.Key_Tab) {
                                insert(cursorPosition, "    ")
                            } else if (e.key === Qt.Key_Escape && finder.visible) {
                                finder.visible = false
                            } else {
                                return
                            }
                            e.accepted = true
                        }

                        Rectangle { // the cursor's line
                            z: -1
                            x: -editor.x
                            width: Math.max(editor.width, scroll.width)
                            y: editor.cursorRectangle.y
                            height: editor.cursorRectangle.height
                            visible: editor.activeFocus
                            color: "#131b23"
                        }
                        Item { // the lines' numbers, only those in sight
                            id: numbers
                            readonly property Flickable view: scroll.contentItem as Flickable
                            readonly property real step: editor.contentHeight / Math.max(1, editor.lineCount)
                            readonly property int first: Math.max(0, Math.floor((view.contentY - editor.topPadding) / step))
                            x: view.contentX + 8
                            width: digits.width
                            Repeater {
                                model: Math.ceil(scroll.height / numbers.step) + 1
                                Text {
                                    required property int index
                                    readonly property int line: numbers.first + index
                                    visible: line < editor.lineCount
                                    y: editor.topPadding + line * numbers.step
                                    width: numbers.width
                                    height: numbers.step
                                    horizontalAlignment: Text.AlignRight
                                    verticalAlignment: Text.AlignVCenter
                                    text: line + 1
                                    font: editor.font
                                    color: line + 1 === work.problemLine && work.problemName === work.current?.name ? "#ff8a80" : "#46525f"
                                }
                            }
                            TextMetrics { id: digits; font: editor.font; text: "0".repeat(Math.max(2, String(editor.lineCount).length)) }
                        }
                    }
                }
            }

            // What's wrong, or that all is well
            Rectangle {
                id: status
                function go() {
                    const at = work.goToProblem()
                    if (at >= 0)
                        window.select(at, at)
                }
                Layout.fillWidth: true
                implicitHeight: said.implicitHeight + 14
                color: work.problem ? Theme.wrong : Theme.window
                Label {
                    id: said
                    anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 12 }
                    elide: Text.ElideRight
                    color: work.problem ? Theme.text : Theme.faint
                    text: work.problem ? (work.problemLine ? qsTr("%1, line %2: %3").arg(work.problemName).arg(work.problemLine).arg(work.problem) : work.problem)
                        : again.running ? qsTr("That change needed the preview to load again.")
                        : work.running ? qsTr("%1 is in the preview and follows what you write.").arg(work.previewed.split("/").pop())
                        : qsTr("No preview")
                }
                HoverHandler { enabled: work.problemLine > 0; cursorShape: Qt.PointingHandCursor }
                TapHandler { enabled: work.problemLine > 0; onTapped: status.go() }
            }
        }
    }
}
