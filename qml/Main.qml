pragma ComponentBehavior: Bound
import QtCore
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import Facet

ApplicationWindow {
    id: window

    readonly property bool mobile: work.mobile
    // Sizes in the units Qt Quick uses, so a phone is as large here as its apps think it is.
    readonly property var sizes: [
        { name: qsTr("Phone"), w: 390, h: 844 }, { name: qsTr("Tablet"), w: 1024, h: 768 },
        { name: qsTr("Window"), w: 0, h: 0 }]
    property alias work: work
    property alias editor: editor
    readonly property alias said: said.text // the status line
    property bool sure: false // to close with changes that aren't saved
    property bool started: false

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
        if (mobile && !started) // it would cover the editor before anyone asked for it
            return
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
    // Android first has to allow it.
    function pick(dialog) {
        if (work.mayReadShared())
            dialog.open()
        else
            access.open()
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
    // While it's true, the text gets the focus without the on-screen keyboard: that comes with a
    // tap, not with a file that was opened, nor when Facet starts.
    property bool quiet: mobile
    // From the toolbox, at the cursor. The keyboard doesn't come up for it.
    function insertTool(index) {
        Qt.inputMethod.commit()
        suggestions.close()
        editor.deselect()
        editor.cursorPosition = work.insertComponent(index, editor.cursorPosition)
    }
    function openTools() {
        if (side.visible) {
            side.tab = 1
        } else {
            drawer.tab = 1
            drawer.open()
        }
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
        onCurrentChanged: cursor => {
            editor.cursorPosition = Math.min(cursor, editor.length)
            const before = window.quiet
            window.quiet = window.mobile
            editor.forceActiveFocus()
            window.quiet = before
        }
        onCrashedAndBack: again.restart()
    }
    Timer { id: again; interval: 4000 }
    Timer { id: back; property string names; interval: 10000 }

    Component.onCompleted: {
        look()
        const given = Application.arguments.slice(1).find(a => !a.startsWith("-"))
        if (given) {
            if (work.open(work.url(given)))
                settings.last = work.url(given)
        } else if (settings.last) {
            work.open(settings.last)
        }
        const first = work.current
        const names = work.restore()
        if (!work.current)
            work.openSample()
        if (given && first)
            work.show(first)
        preview(first ?? work.current)
        if (names.length) {
            back.names = names.join(", ")
            back.restart()
        }
    }

    onActiveChanged: {
        if (!active)
            return
        work.refresh() // files may have changed while another program was in front
        Qt.callLater(() => { window.quiet = false })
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
                work.discard() // what is saved has nothing to discard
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

    MessageDialog {
        id: access
        text: qsTr("Let Facet open your folders?")
        informativeText: qsTr("Android asks for this once. Turn on the switch for Facet, then come back.")
        buttons: MessageDialog.Ok | MessageDialog.Cancel
        onButtonClicked: (button, role) => { if (button === MessageDialog.Ok) work.askForShared() }
    }

    Action { id: newFile; text: qsTr("New…"); shortcut: StandardKey.New; onTriggered: starters.show() }
    Action { id: openFile; text: qsTr("Open…"); shortcut: StandardKey.Open; onTriggered: window.pick(fileDialog) }
    Action { id: openFolder; text: qsTr("Open Folder…"); shortcut: "Ctrl+Shift+O"; onTriggered: window.pick(folderDialog) }
    Action { id: save; text: qsTr("Save"); shortcut: StandardKey.Save; enabled: work.current?.modified ?? false; onTriggered: work.save(work.current) }
    Action { id: saveAll; text: qsTr("Save All"); shortcut: "Ctrl+Alt+S"; enabled: work.modified; onTriggered: work.saveAll() }
    Action { id: closeIt; text: qsTr("Close File"); shortcut: StandardKey.Close; enabled: !!work.current; onTriggered: window.closeFile(work.current) }
    Action { id: undo; text: qsTr("Undo"); shortcut: StandardKey.Undo; enabled: work.current?.canUndo ?? false; onTriggered: editor.undo() }
    Action { id: redo; text: qsTr("Redo"); shortcut: StandardKey.Redo; enabled: work.current?.canRedo ?? false; onTriggered: editor.redo() }
    Action { id: find; text: qsTr("Find…"); shortcut: StandardKey.Find; onTriggered: finder.show() }
    Action { id: findOn; text: qsTr("Find Next"); shortcut: StandardKey.FindNext; onTriggered: window.findNext(false) }
    Action { id: findBack; text: qsTr("Find Previous"); shortcut: StandardKey.FindPrevious; onTriggered: window.findNext(true) }
    Action { id: complete; text: qsTr("Suggestions"); shortcut: Qt.platform.os === "osx" ? "Meta+Space" : "Ctrl+Space"; enabled: !!work.current; onTriggered: { editor.forceActiveFocus(); suggestions.suggest(true) } }
    Action { id: insertOne; text: qsTr("Insert Component…"); shortcut: "Ctrl+Shift+I"; enabled: !!work.current; onTriggered: window.openTools() }
    Action { id: comment; text: qsTr("Comment"); shortcut: "Ctrl+/"; enabled: !!work.current; onTriggered: work.toggleComment(editor.selectionStart, editor.selectionEnd) }
    Action { id: larger; text: qsTr("Larger Text"); shortcut: StandardKey.ZoomIn; onTriggered: settings.textSize = Math.min(settings.textSize + 1, 20) }
    Action { id: smaller; text: qsTr("Smaller Text"); shortcut: StandardKey.ZoomOut; onTriggered: settings.textSize = Math.max(settings.textSize - 1, -5) }
    Action { id: previewThis; text: qsTr("Preview This File"); shortcut: "Ctrl+R"; enabled: !!work.current; onTriggered: { window.started = true; window.preview(work.current) } }
    Action { id: previewAgain; text: qsTr("Start Again"); shortcut: "Ctrl+Shift+R"; onTriggered: { window.started = true; window.preview() } }
    Action { id: stop; text: qsTr("Stop"); enabled: work.running; onTriggered: work.stopPreview() }
    Action { id: toProblem; text: qsTr("Go to Problem"); shortcut: "Ctrl+E"; enabled: status.somewhere; onTriggered: status.go() }
    Action { id: messages; text: qsTr("Messages"); shortcut: "Ctrl+Shift+M"; checkable: true }
    Action { id: manual; text: qsTr("Manual"); shortcut: StandardKey.HelpContents; onTriggered: Qt.openUrlExternally("https://github.com/deveshrai/facet/blob/main/docs/MANUAL.md") }

    menuBar: window.mobile ? null : menus
    MenuBar {
        id: menus
        visible: !window.mobile
        Menu {
            title: qsTr("File")
            MenuItem { action: newFile }
            MenuItem { action: openFile }
            MenuItem { action: openFolder }
            MenuSeparator {}
            MenuItem { action: save }
            MenuItem { action: saveAll }
            MenuItem { action: closeIt }
        }
        Menu {
            title: qsTr("Edit")
            MenuItem { action: undo }
            MenuItem { action: redo }
            MenuSeparator {}
            MenuItem { action: find }
            MenuItem { action: findOn }
            MenuItem { action: findBack }
            MenuSeparator {}
            MenuItem { action: complete }
            MenuItem { action: insertOne }
            MenuItem { action: comment }
        }
        Menu {
            title: qsTr("View")
            MenuItem { action: larger }
            MenuItem { action: smaller }
        }
        Menu {
            title: qsTr("Preview")
            MenuItem { action: previewThis }
            MenuItem { action: previewAgain }
            MenuItem { action: stop }
            MenuSeparator {}
            MenuItem { action: toProblem }
            MenuItem { action: messages }
        }
        Menu {
            title: qsTr("Help")
            MenuItem { action: manual }
        }
    }
    // All of it in one, where there is no menu bar.
    component Entry: MenuItem {
        implicitHeight: visible ? 44 : 0
        contentItem: Text { text: parent.text; color: Theme.text; opacity: parent.enabled ? 1 : 0.4; verticalAlignment: Text.AlignVCenter; leftPadding: 6 }
        background: Rectangle { color: parent.highlighted || parent.down ? Theme.chosen : "transparent" }
    }
    Menu {
        id: more
        width: 240
        height: Math.min(implicitHeight, window.height - 80)
        background: Rectangle { color: Theme.side; border.color: Theme.line; radius: 10 }
        Entry { action: newFile }
        Entry { action: openFile }
        Entry { action: openFolder }
        Entry { text: qsTr("Files of %1").arg(work.folder.split("/").pop()); visible: !side.visible; onTriggered: { drawer.tab = 0; drawer.open() } }
        Entry { action: insertOne }
        Entry { action: save }
        Entry { action: saveAll }
        Entry { action: undo }
        Entry { action: redo }
        Entry { action: find }
        Entry { action: comment }
        Entry { action: larger }
        Entry { action: smaller }
        Entry { action: previewAgain }
        Entry { text: messages.text; onTriggered: messages.checked = !messages.checked }
        Entry { action: manual }
    }
    NewFile {
        id: starters
        work: work
        onCreated: window.preview(work.current)
    }
    Drawer {
        id: drawer
        property alias tab: drawn.tab
        width: Math.min(300, window.width - 60)
        height: window.height
        background: Rectangle { color: Theme.side }
        Side { id: drawn; anchors.fill: parent; anchors.topMargin: window.contentItem.SafeArea.margins.top; onPicked: drawer.close() }
    }

    RowLayout {
        anchors.fill: parent
        anchors.topMargin: parent.SafeArea.margins.top
        anchors.leftMargin: parent.SafeArea.margins.left
        anchors.rightMargin: parent.SafeArea.margins.right
        anchors.bottomMargin: parent.SafeArea.margins.bottom
        spacing: 0

        // The folder's files, or the toolbox
        Rectangle {
            id: side
            property alias tab: beside.tab
            Layout.fillHeight: true
            Layout.preferredWidth: 220
            visible: window.width >= 720
            color: Theme.side
            Side { id: beside; anchors.fill: parent }
        }

        ColumnLayout {
            id: middle
            spacing: 0

            // Open files, and what to do with the preview
            RowLayout {
                Layout.fillWidth: true
                Layout.margins: 6
                spacing: 6
                Tool {
                    visible: window.mobile
                    text: "☰"
                    Accessible.name: qsTr("Menu")
                    onClicked: more.popup(this, 0, height + 4)
                }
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
                Tool {
                    visible: !side.visible
                    text: "+"
                    Accessible.name: insertOne.text
                    enabled: !!work.current
                    onClicked: window.openTools()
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
                    strong: !work.running || work.hidden || work.previewed !== work.current?.path
                    text: work.running && !strong ? qsTr("Stop") : qsTr("Preview")
                    enabled: !!work.current
                    onClicked: {
                        window.started = true
                        if (work.running && work.hidden && work.previewed === work.current.path)
                            work.showPreview()
                        else if (strong)
                            window.preview(work.current)
                        else
                            work.stopPreview()
                    }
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
                id: paper
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.page

                Suggestions { id: suggestions; work: work; editor: editor; area: paper; touch: window.mobile }

                ScrollView {
                    id: scroll
                    anchors.fill: parent
                    clip: true
                    // A keyboard that opens, or the messages, must not cover the line one is in.
                    property real was: 0
                    onHeightChanged: {
                        const view = contentItem as Flickable, line = editor.cursorRectangle
                        if (height < was && editor.activeFocus && line.y >= view.contentY && line.y < view.contentY + was)
                            view.contentY = Math.max(view.contentY, line.y + 2 * line.height - height)
                        was = height
                    }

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
                        activeFocusOnPress: !window.quiet
                        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                        leftPadding: numbers.width + 22
                        topPadding: 8
                        bottomPadding: 8
                        background: null
                        onCursorPositionChanged: { work.rememberCursor(cursorPosition); suggestions.moved() }
                        onTextEdited: suggestions.edited()
                        onPreeditTextChanged: suggestions.edited()
                        onActiveFocusChanged: if (!activeFocus) suggestions.close()
                        Keys.onPressed: e => {
                            if (suggestions.key(e)) {
                                e.accepted = true
                                return
                            }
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
                                    color: line + 1 === work.problemLine && work.problemName === work.current?.name ? "#ff8a80"
                                         : line + 1 === work.messages.troubleLine && work.messages.troubleName === work.current?.name ? "#ffcc80" : "#46525f"
                                }
                            }
                            TextMetrics { id: digits; font: editor.font; text: "0".repeat(Math.max(2, String(editor.lineCount).length)) }
                        }
                    }
                }
            }

            MessageList {
                id: heard
                Layout.fillWidth: true
                // An on-screen keyboard leaves little: the code comes first.
                Layout.preferredHeight: Math.round(Math.min(260, middle.height * 0.35))
                visible: messages.checked && middle.height >= 260
                messages: work.messages
                touch: window.mobile
                onPicked: row => {
                    const at = work.goToMessage(row)
                    if (at >= 0)
                        window.select(at, at)
                }
                onClosed: messages.checked = false
            }

            // What's wrong, or that all is well
            Rectangle {
                id: status
                readonly property bool trouble: !work.problem && !!work.messages.trouble
                readonly property bool somewhere: work.problemLine > 0 || work.messages.troubleLine > 0
                function go() {
                    const at = work.goToProblem()
                    if (at >= 0)
                        window.select(at, at)
                }
                Layout.fillWidth: true
                implicitHeight: Math.max(said.implicitHeight + 14, count.visible ? count.height : 0)
                color: work.problem ? Theme.wrong : trouble ? Theme.note : Theme.window
                Label {
                    id: said
                    anchors { left: parent.left; right: count.visible ? count.left : parent.right; verticalCenter: parent.verticalCenter; margins: 12 }
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    color: work.problem || status.trouble ? Theme.text : Theme.faint
                    text: work.problem ? (work.problemLine ? qsTr("%1, line %2: %3").arg(work.problemName).arg(work.problemLine).arg(work.problem) : work.problem)
                        : again.running ? qsTr("The preview crashed and is back.")
                        : back.running ? qsTr("Your changes from last time are back, not saved yet: %1").arg(back.names)
                        : status.trouble ? qsTr("%1, line %2: %3").arg(work.messages.troubleName).arg(work.messages.troubleLine).arg(work.messages.trouble)
                        : work.hidden ? qsTr("%1 is in the preview, which is out of sight.").arg(work.previewed.split("/").pop())
                        : work.running ? qsTr("%1 is in the preview and follows what you write.").arg(work.previewed.split("/").pop())
                        : qsTr("No preview")
                }
                HoverHandler { enabled: status.somewhere; cursorShape: Qt.PointingHandCursor }
                TapHandler { enabled: status.somewhere; onTapped: status.go() }
                Tool {
                    id: count
                    anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
                    height: window.mobile ? 40 : 28
                    visible: work.messages.count > 0 && !heard.visible
                    text: qsTr("Messages: %1").arg(work.messages.count)
                    onClicked: {
                        messages.checked = true
                        if (!heard.visible)
                            Qt.inputMethod.hide()
                    }
                }
            }
        }
    }

    component Side: ColumnLayout {
        id: both
        property int tab: 0
        signal picked()
        spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 6
            Layout.bottomMargin: 0
            spacing: 2
            Repeater {
                model: [qsTr("Files"), qsTr("Components")]
                Tool {
                    required property string modelData
                    required property int index
                    Layout.fillWidth: true
                    text: modelData
                    checked: both.tab === index
                    onClicked: both.tab = index
                }
            }
        }
        StackLayout {
            currentIndex: both.tab
            FileList { onPicked: both.picked() }
            Toolbox {
                work: work
                touch: window.mobile
                onPicked: index => { window.insertTool(index); both.picked() }
            }
        }
    }
    component FileList: ColumnLayout {
        id: list
        signal picked()
        property var closed: ({}) // folders whose files don't show
        readonly property var rows: {
            const top = { folders: {}, files: [] }
            for (const n of work.names) {
                const way = n.split("/")
                let at = top
                for (const f of way.slice(0, -1))
                    at = at.folders[f] ?? (at.folders[f] = { folders: {}, files: [] })
                at.files.push(way[way.length - 1])
            }
            const r = []
            const add = (from, path, depth) => {
                for (const f of Object.keys(from.folders).sort((a, b) => a.localeCompare(b))) {
                    r.push({ name: f, path: path + f, depth: depth, folder: true })
                    if (!closed[path + f])
                        add(from.folders[f], path + f + "/", depth + 1)
                }
                for (const f of from.files)
                    r.push({ name: f, path: path + f, depth: depth, folder: false })
            }
            add(top, "", 0)
            return r
        }
        spacing: 0
        RowLayout {
            Layout.margins: 6
            Layout.leftMargin: 14
            spacing: 8
            Pic { paths: Icons.paths["folder, open"]; color: Theme.accent }
            Label {
                Layout.fillWidth: true
                text: work.folder.split("/").pop()
                color: Theme.faint
                font.weight: Font.DemiBold
                elide: Text.ElideMiddle
            }
            Tool { text: qsTr("New"); onClicked: { list.picked(); newFile.trigger() } }
        }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            leftMargin: 6
            model: list.rows.length
            ScrollBar.vertical: ScrollBar {}
            delegate: Tool {
                id: entry
                required property int index
                readonly property var it: list.rows[index] ?? { name: "", path: "", depth: 0, folder: false }
                readonly property string path: work.folder + "/" + it.path
                width: ListView.view.width - 12
                implicitHeight: window.mobile ? 44 : 32
                leftPadding: 8 + 16 * Math.min(it.depth, 6)
                text: it.name
                checked: !it.folder && work.current?.path === path
                contentItem: RowLayout {
                    spacing: 8
                    Pic {
                        paths: !entry.it.folder ? Icons.file(entry.text) : Icons.paths[list.closed[entry.it.path] ? "folder" : "folder, open"]
                        color: entry.it.folder ? Theme.accent : entry.text.endsWith(".qml") ? Icons.color("Buttons") : Icons.color("Text")
                    }
                    Label {
                        Layout.fillWidth: true
                        text: entry.text
                        color: Theme.text
                        elide: Text.ElideMiddle
                    }
                    Rectangle { // the one in the preview
                        visible: work.running && work.previewed === entry.path
                        implicitWidth: 7; implicitHeight: 7; radius: 4
                        color: Theme.accent
                    }
                }
                onClicked: {
                    if (it.folder) {
                        list.closed = Object.assign({}, list.closed, { [it.path]: !list.closed[it.path] })
                        return
                    }
                    work.openName(it.path)
                    list.picked()
                }
            }
        }
    }
}
