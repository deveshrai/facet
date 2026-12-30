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
        property string exportId
        property string exportPlace
        property bool autoClose: true
        property bool autoTidy: false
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
    // C++ that came from elsewhere isn't built, and so not run, before someone says so.
    property var asked: []
    readonly property bool page: (work.current?.path ?? "").endsWith(".qml") // not JavaScript or C++
    readonly property bool cpp: work.isCode(work.current?.path ?? "")
    function askToBuild() {
        asked = asked.concat([work.folder])
        Qt.callLater(() => { if (work.cpp === Workspace.AskCpp) mayBuild.open() }) // after the window is there
    }
    MessageDialog {
        id: mayBuild
        objectName: "mayBuild"
        text: qsTr("Build the C++ in %1?").arg(work.folder.split("/").pop())
        informativeText: qsTr("The preview then runs it, and it can do all that Facet may do here, such as reading your files. So only say yes to code you trust.") + "\n\n"
            + qsTr("Otherwise the pages are shown with stand-ins in its place. Build C++ in the menu asks again.")
        buttons: MessageDialog.Yes | MessageDialog.No
        onButtonClicked: (button, role) => { if (button === MessageDialog.Yes) work.allowCpp() }
    }
    // While it's true, the text gets the focus without the on-screen keyboard: that comes with a tap
    // on the text, not when Facet starts, a file is opened or a menu closes.
    readonly property bool quiet: mobile && !touched.active && !later.running
    Timer { id: later; interval: 300 } // the text looks at the end of the tap, too
    // From the toolbox, at the cursor. The keyboard doesn't come up for it.
    function insertTool(index) {
        Qt.inputMethod.commit()
        suggestions.close()
        editor.deselect()
        editor.cursorPosition = work.insertComponent(index, editor.cursorPosition)
    }
    // The same for what is in C++: a class in the page, or something new in a class
    function insertOwn(does) {
        const [what, which] = does.split(":")
        Qt.inputMethod.commit()
        suggestions.close()
        if (what === "new")
            starters.begin("", true, parseInt(which), true)
        else if (what === "use")
            editor.cursorPosition = work.insertClass(which, editor.cursorPosition)
        else
            addMember(parseInt(which))
    }
    function addMember(kind) {
        const to = work.classHere(editor.cursorPosition)
        if (!to) {
            wrongThen(qsTr("There is no class with Q_OBJECT in this file."))
            return
        }
        ask.ask({ title: [qsTr("New property for %1"), qsTr("New function for %1"), qsTr("New signal for %1")][kind].arg(to),
                  text: "", button: qsTr("Add"), choice: kind === 0 ? qsTr("Pages may change it") : "",
                  note: [qsTr("Its type and name, such as: int count = 3"), qsTr("As in C++, such as: int sum(int a, int b)"), qsTr("Its name and what it tells, such as: finished(const QString &result)")][kind],
                  then: (written, set) => {
                      const r = work.addMember(kind, written, set)
                      if (!r.wrong)
                          Qt.callLater(() => goTo(r.at))
                      return r.wrong
                  } })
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
        const all = work.matches(what.text, exact.checked, whole.checked)
        let i = back ? all.length - 1 : 0
        if (back)
            for (; i > 0 && all[i] >= editor.selectionStart; --i) {}
        else
            i = Math.max(0, all.findIndex(at => at >= editor.selectionEnd))
        if (back && all.length && all[i] >= editor.selectionStart)
            i = all.length - 1 // around the beginning
        if (all.length)
            editor.select(all[i], all[i] + what.text.length)
        found.text = !what.text ? "" : all.length ? qsTr("%1 of %2").arg(i + 1).arg(all.length) : qsTr("Not found")
    }
    function replaceOne() {
        const here = work.matches(what.text, exact.checked, whole.checked).includes(editor.selectionStart)
        if (here && editor.selectionEnd - editor.selectionStart === what.text.length)
            editor.cursorPosition = work.replaceAt(editor.selectionStart, editor.selectionEnd, withWhat.text)
        findNext(false)
    }
    function replaceAll() {
        const n = work.replaceAll(what.text, withWhat.text, exact.checked, whole.checked)
        found.text = n ? qsTr("%1 replaced").arg(n) : qsTr("Not found")
    }
    function selectPart(p) { editor.select(p.x, p.y) }
    // Moves to a place in the text of the current file.
    function goTo(at) {
        if (at >= 0)
            select(at, at)
    }

    // What the menu of the text is about: the place, and what's there.
    property var spot: ({})
    property int spotAt: 0
    function lookAt(position) {
        const some = editor.selectionEnd > editor.selectionStart
        if (!some || position < editor.selectionStart || position > editor.selectionEnd)
            editor.cursorPosition = position // what is selected stays if the place is in it
        spotAt = position
        spot = work.at(position)
    }
    function lookAtCursor() { spotAt = editor.cursorPosition; spot = work.at(spotAt) }
    function renameSpot() {
        lookAtCursor()
        if (!spot.word)
            return
        const at = spotAt
        ask.ask({ title: qsTr("Rename “%1” in this file").arg(spot.word), text: spot.word, button: qsTr("Rename"),
                  note: qsTr("In all %1 places, but not in texts and comments. Undo takes all of it back.").arg(spot.uses), then: to => work.renameWord(at, to) })
    }
    function askForLine() {
        ask.ask({ title: qsTr("Go to line"), text: String(work.lineAt(editor.cursorPosition)), number: true, button: qsTr("Go"),
                  note: qsTr("1 to %1").arg(work.lineCount()), then: t => {
                      const n = parseInt(t)
                      if (!(n >= 1 && n <= work.lineCount()))
                          return qsTr("There is no line %1").arg(t)
                      Qt.callLater(() => goTo(work.lineStart(n)))
                      return ""
                  } })
    }
    function newFolder(into) {
        ask.ask({ title: qsTr("New folder"), text: "", button: qsTr("Next"), note: qsTr("It's made together with its first file."), then: t => {
            const wrong = work.badName(t)
            if (!wrong)
                Qt.callLater(() => starters.show(into ? into + "/" + t : t))
            return wrong
        } })
    }
    function renameFile(path, folder) {
        const name = path.split("/").pop(), users = folder ? [] : work.usersOf(path)
        ask.ask({ title: qsTr("Rename %1").arg(name), text: name, button: qsTr("Rename"),
                  choice: users.length ? qsTr("Also change it in %1").arg(users.join(", ")) : "",
                  note: users.length ? qsTr("Those files open with the change in them, for you to save.")
                      : folder ? qsTr("An import that names the folder has to be changed by hand.") : "",
                  then: (to, also) => work.renameFile(path, to, also) })
    }
    function duplicateFile(path) {
        ask.ask({ title: qsTr("Duplicate %1").arg(path.split("/").pop()), text: work.nameForCopy(path), button: qsTr("Duplicate"),
                  then: to => work.duplicateFile(path, to) })
    }
    function deleteFile(path, folder) {
        sureDelete.path = path
        sureDelete.folder = folder
        sureDelete.open()
    }
    function menuForFile(item, path, folder) {
        fileMenu.path = path
        fileMenu.folder = folder
        fileMenu.popup(item, 24, item.height)
    }

    Workspace {
        id: work
        editor: editor.textDocument
        textSize: settings.textSize
        autoClose: settings.autoClose
        autoTidy: settings.autoTidy
        onTyped: suggestions.edited()
        onCppChanged: {
            if (cpp !== Workspace.AskCpp)
                mayBuild.close() // it was about another folder
            else if (!window.asked.includes(folder))
                window.askToBuild()
        }
        onCurrentChanged: cursor => {
            suggestions.close()
            editor.cursorPosition = Math.min(cursor, editor.length)
            editor.forceActiveFocus()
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
        nameFilters: [qsTr("Files Facet can open (*.qml *.js *.mjs *.h *.hpp *.cpp *.cc)"), qsTr("QML files (*.qml)"), qsTr("JavaScript files (*.js *.mjs)"), qsTr("C++ files (*.h *.hpp *.cpp *.cc)")]
        onAccepted: window.start(selectedFile)
    }
    FolderDialog { id: folderDialog; onAccepted: window.start(selectedFolder) }

    MessageDialog {
        id: sureDelete
        property string path
        property bool folder
        readonly property string name: path.split("/").pop()
        text: work.canTrash ? qsTr("Move %1 to the trash?").arg(name) : qsTr("Delete %1? It can't be brought back.").arg(name)
        informativeText: folder ? qsTr("Files in it: %1").arg(path ? work.filesIn(path) : 0) : ""
        buttons: MessageDialog.Ok | MessageDialog.Cancel
        onButtonClicked: (button, role) => {
            if (button === MessageDialog.Ok)
                window.wrongThen(work.removeFile(path))
        }
    }
    MessageDialog { id: sorry; buttons: MessageDialog.Ok }
    function wrongThen(wrong) {
        if (!wrong)
            return
        sorry.text = wrong
        sorry.open()
    }
    FileDialog {
        id: saveDialog
        property File file
        fileMode: FileDialog.SaveFile
        nameFilters: fileDialog.nameFilters
        onAccepted: window.wrongThen(work.saveAs(file, selectedFile))
    }
    function saveAs(file) {
        saveDialog.file = file
        saveDialog.currentFolder = work.url(file.path.split("/").slice(0, -1).join("/"))
        saveDialog.selectedFile = work.url(file.path)
        window.pick(saveDialog)
    }
    ColorDialog {
        id: colors
        property int from
        property int to
        options: ColorDialog.ShowAlphaChannel
        onAccepted: editor.cursorPosition = work.setColor(from, to, selectedColor)
    }
    Ask { id: ask }
    SearchAll {
        id: everywhere
        work: work
        onPicked: (name, line) => window.goTo(work.goToLine(name, line))
    }
    ExportDialog {
        id: exporter
        work: work
        lastId: settings.exportId
        lastPlace: settings.exportPlace
        onExported: (id, place) => { settings.exportId = id; settings.exportPlace = place }
        onGoThere: path => window.start(work.url(path))
        onAccessNeeded: access.open()
    }

    MessageDialog {
        id: access
        text: qsTr("Let Facet open your folders?")
        informativeText: qsTr("Android asks for this once. Turn on the switch for Facet, then come back.")
        buttons: MessageDialog.Ok | MessageDialog.Cancel
        onButtonClicked: (button, role) => { if (button === MessageDialog.Ok) work.askForShared() }
    }

    Action { id: newFile; icon.name: "document-new"; text: qsTr("New…"); shortcut: StandardKey.New; onTriggered: starters.show() }
    Action { id: openFile; icon.name: "document-open"; text: qsTr("Open…"); shortcut: StandardKey.Open; onTriggered: window.pick(fileDialog) }
    Action { id: openFolder; icon.name: "folder-open"; text: qsTr("Open Folder…"); shortcut: "Ctrl+Shift+O"; onTriggered: window.pick(folderDialog) }
    Action { id: save; icon.name: "document-save"; text: qsTr("Save"); shortcut: StandardKey.Save; enabled: work.current?.modified ?? false; onTriggered: work.save(work.current) }
    Action { id: saveAll; icon.name: "document-save-all"; text: qsTr("Save All"); shortcut: "Ctrl+Alt+S"; enabled: work.modified; onTriggered: work.saveAll() }
    Action { id: saveCopy; icon.name: "document-save-as"; text: qsTr("Save As…"); shortcut: StandardKey.SaveAs; enabled: !!work.current; onTriggered: window.saveAs(work.current) }
    Action { id: exportIt; icon.name: "document-export"; text: qsTr("Export as Qt Project…"); enabled: work.names.length > 0; onTriggered: exporter.show() }
    Action { id: closeIt; icon.name: "window-close"; text: qsTr("Close File"); shortcut: StandardKey.Close; enabled: !!work.current; onTriggered: window.closeFile(work.current) }
    Action { id: undo; icon.name: "edit-undo"; text: qsTr("Undo"); shortcut: StandardKey.Undo; enabled: work.current?.canUndo ?? false; onTriggered: editor.undo() }
    Action { id: redo; icon.name: "edit-redo"; text: qsTr("Redo"); shortcut: StandardKey.Redo; enabled: work.current?.canRedo ?? false; onTriggered: editor.redo() }
    // These have no shortcut here: the text does them itself, and so do other fields.
    readonly property bool some: editor.selectionEnd > editor.selectionStart
    Action { id: cut; icon.name: "edit-cut"; text: qsTr("Cut"); enabled: window.some; onTriggered: editor.cut() }
    Action { id: copy; icon.name: "edit-copy"; text: qsTr("Copy"); enabled: window.some; onTriggered: editor.copy() }
    Action { id: paste; icon.name: "edit-paste"; text: qsTr("Paste"); enabled: !!work.current && editor.canPaste; onTriggered: work.paste() }
    Action { id: deleteIt; icon.name: "edit-delete"; text: qsTr("Delete"); enabled: window.some; onTriggered: editor.remove(editor.selectionStart, editor.selectionEnd) }
    Action { id: selectAll; icon.name: "edit-select-all"; text: qsTr("Select All"); enabled: editor.length > 0; onTriggered: { editor.forceActiveFocus(); editor.selectAll() } }
    Action { id: selectMore; icon.name: "select-more"; text: qsTr("Select More"); shortcut: "Ctrl+Shift+E"; enabled: editor.length > 0; onTriggered: window.selectPart(work.larger(editor.selectionStart, editor.selectionEnd)) }
    Action { id: duplicate; icon.name: "edit-duplicate"; text: qsTr("Duplicate"); shortcut: "Ctrl+D"; enabled: !!work.current; onTriggered: window.selectPart(work.duplicateLines(editor.selectionStart, editor.selectionEnd)) }
    Action { id: deleteLines; icon.name: "delete-lines"; text: qsTr("Delete Lines"); shortcut: "Ctrl+Shift+K"; enabled: !!work.current; onTriggered: window.selectPart(work.deleteLines(editor.selectionStart, editor.selectionEnd)) }
    Action { id: moveUp; icon.name: "go-up"; text: qsTr("Move Up"); shortcut: "Alt+Up"; enabled: !!work.current; onTriggered: window.selectPart(work.moveLines(editor.selectionStart, editor.selectionEnd, true)) }
    Action { id: moveDown; icon.name: "go-down"; text: qsTr("Move Down"); shortcut: "Alt+Down"; enabled: !!work.current; onTriggered: window.selectPart(work.moveLines(editor.selectionStart, editor.selectionEnd, false)) }
    Action { id: indent; icon.name: "format-indent-more"; text: qsTr("Indent"); shortcut: "Ctrl+]"; enabled: !!work.current; onTriggered: work.indent(editor.selectionStart, editor.selectionEnd, false) }
    Action { id: outdent; icon.name: "format-indent-less"; text: qsTr("Outdent"); shortcut: "Ctrl+["; enabled: !!work.current; onTriggered: work.indent(editor.selectionStart, editor.selectionEnd, true) }
    Action { id: tidy; icon.name: "tidy"; text: window.some ? qsTr("Tidy Up Selection") : qsTr("Tidy Up"); shortcut: "Ctrl+Alt+L"; enabled: !!work.current; onTriggered: work.tidy(editor.selectionStart, editor.selectionEnd) }
    Action { id: renameIt; icon.name: "edit-rename"; text: qsTr("Rename…"); shortcut: "F2"; enabled: !!work.current; onTriggered: window.renameSpot() }
    Action { id: definition; icon.name: "go-jump"; text: qsTr("Go to Definition"); shortcut: "F12"; enabled: !!work.current; onTriggered: window.goTo(work.goToDefinition(editor.cursorPosition)) }
    Action { id: helpHere; icon.name: "help-faq"; text: qsTr("Help on This"); shortcut: "Shift+F1"; enabled: !!work.current; onTriggered: { window.lookAtCursor(); if (window.spot.type) Qt.openUrlExternally(work.helpFor(window.spot.type)) } }
    Action { id: find; icon.name: "edit-find"; text: qsTr("Find…"); shortcut: StandardKey.Find; onTriggered: finder.show() }
    Action { id: replaceIt; icon.name: "edit-find-replace"; text: qsTr("Replace…"); shortcut: Qt.platform.os === "osx" ? "Ctrl+Alt+F" : "Ctrl+H"; enabled: !!work.current; onTriggered: finder.show(true) }
    Action { id: findAll; icon.name: "find-all"; text: qsTr("Find in All Files…"); shortcut: "Ctrl+Shift+F"; enabled: work.names.length > 0; onTriggered: everywhere.show(editor.selectedText.includes("\u2029") ? "" : editor.selectedText) }
    Action { id: toLine; icon.name: "go-line"; text: qsTr("Go to Line…"); shortcut: "Ctrl+L"; enabled: !!work.current; onTriggered: window.askForLine() }
    Action { id: findOn; icon.name: "go-next"; text: qsTr("Find Next"); shortcut: StandardKey.FindNext; onTriggered: window.findNext(false) }
    Action { id: findBack; icon.name: "go-previous"; text: qsTr("Find Previous"); shortcut: StandardKey.FindPrevious; onTriggered: window.findNext(true) }
    Action { id: complete; icon.name: "suggestions"; text: qsTr("Suggestions"); shortcut: Qt.platform.os === "osx" ? "Meta+Space" : "Ctrl+Space"; enabled: window.page || window.cpp; onTriggered: { editor.forceActiveFocus(); suggestions.suggest(true) } }
    Action { id: insertOne; icon.name: "insert-object"; text: qsTr("Insert Component…"); shortcut: "Ctrl+Shift+I"; enabled: window.page || window.cpp; onTriggered: window.openTools() }
    Action { id: comment; icon.name: "comment"; text: qsTr("Comment"); shortcut: "Ctrl+/"; enabled: !!work.current; onTriggered: work.toggleComment(editor.selectionStart, editor.selectionEnd) }
    Action { id: addProperty; icon.name: "add:0"; text: qsTr("Add Property…"); enabled: window.cpp; onTriggered: window.addMember(0) }
    Action { id: addFunction; icon.name: "add:1"; text: qsTr("Add Function…"); enabled: window.cpp; onTriggered: window.addMember(1) }
    Action { id: addSignal; icon.name: "add:2"; text: qsTr("Add Signal…"); enabled: window.cpp; onTriggered: window.addMember(2) }
    Action { id: other; icon.name: "go-other"; text: work.current?.name.includes(".h") ? qsTr("Go to Its .cpp") : qsTr("Go to Its .h"); shortcut: "F4"; enabled: window.cpp && work.hasOther(); onTriggered: work.openOther() }
    Action { id: newClass; icon.name: "class-new"; text: qsTr("New C++ Class…"); enabled: work.folder !== ""; onTriggered: starters.show("", true) }
    Action { id: buildCpp; icon.name: "build"; text: qsTr("Build C++"); shortcut: "Ctrl+B"; enabled: work.cpp !== Workspace.NoCpp; onTriggered: work.cpp === Workspace.AskCpp ? window.askToBuild() : work.buildCpp() }
    Action { id: autoClose; icon.name: "auto-close"; text: qsTr("Close Brackets and Quotes"); checkable: true; checked: settings.autoClose; onToggled: settings.autoClose = checked }
    Action { id: autoTidy; icon.name: "tidy"; text: qsTr("Tidy Up Automatically"); checkable: true; checked: settings.autoTidy; onToggled: settings.autoTidy = checked }
    Action { id: larger; icon.name: "zoom-in"; text: qsTr("Larger Text"); shortcut: StandardKey.ZoomIn; onTriggered: settings.textSize = Math.min(settings.textSize + 1, 20) }
    Action { id: smaller; icon.name: "zoom-out"; text: qsTr("Smaller Text"); shortcut: StandardKey.ZoomOut; onTriggered: settings.textSize = Math.max(settings.textSize - 1, -5) }
    Action { id: previewThis; icon.name: "media-playback-start"; text: qsTr("Preview This File"); shortcut: "Ctrl+R"; enabled: !!work.current; onTriggered: { window.started = true; window.preview(work.current) } }
    Action { id: previewAgain; icon.name: "view-refresh"; text: qsTr("Start Again"); shortcut: "Ctrl+Shift+R"; onTriggered: { window.started = true; window.preview() } }
    Action { id: stop; icon.name: "media-playback-stop"; text: qsTr("Stop"); enabled: work.running; onTriggered: work.stopPreview() }
    Action { id: toProblem; icon.name: "dialog-warning"; text: qsTr("Go to Problem"); shortcut: "Ctrl+E"; enabled: status.somewhere; onTriggered: status.go() }
    Action { id: messages; icon.name: "dialog-information"; text: qsTr("Messages"); shortcut: "Ctrl+Shift+M"; checkable: true }
    Action { id: manual; icon.name: "help-about"; text: qsTr("Manual"); shortcut: StandardKey.HelpContents; onTriggered: Qt.openUrlExternally("https://github.com/deveshrai/facet/blob/main/docs/MANUAL.md") }

    menuBar: window.mobile ? null : menus
    MenuBar {
        id: menus
        visible: !window.mobile
        Menu {
            title: qsTr("File")
            MenuItem { action: newFile }
            MenuItem { action: newClass }
            MenuItem { action: openFile }
            MenuItem { action: openFolder }
            MenuSeparator {}
            MenuItem { action: save }
            MenuItem { action: saveCopy }
            MenuItem { action: saveAll }
            MenuItem { action: closeIt }
            MenuSeparator {}
            MenuItem { action: exportIt }
        }
        Menu {
            title: qsTr("Edit")
            MenuItem { action: undo }
            MenuItem { action: redo }
            MenuSeparator {}
            MenuItem { action: cut }
            MenuItem { action: copy }
            MenuItem { action: paste }
            MenuItem { action: selectAll }
            MenuItem { action: selectMore }
            MenuSeparator {}
            MenuItem { action: find }
            MenuItem { action: replaceIt }
            MenuItem { action: findOn }
            MenuItem { action: findBack }
            MenuItem { action: findAll }
        }
        Menu {
            title: qsTr("Code")
            MenuItem { action: complete }
            MenuItem { action: insertOne }
            MenuItem { action: addProperty }
            MenuItem { action: addFunction }
            MenuItem { action: addSignal }
            MenuSeparator {}
            MenuItem { action: definition }
            MenuItem { action: other }
            MenuItem { action: toLine }
            MenuItem { action: renameIt }
            MenuSeparator {}
            MenuItem { action: comment }
            MenuItem { action: tidy }
            MenuItem { action: duplicate }
            MenuItem { action: deleteLines }
            MenuItem { action: moveUp }
            MenuItem { action: moveDown }
            MenuItem { action: indent }
            MenuItem { action: outdent }
            MenuSeparator {}
            MenuItem { action: autoClose }
            MenuItem { action: autoTidy }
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
            MenuItem { action: buildCpp }
            MenuSeparator {}
            MenuItem { action: toProblem }
            MenuItem { action: messages }
        }
        Menu {
            title: qsTr("Help")
            MenuItem { action: helpHere }
            MenuItem { action: manual }
        }
    }
    // All of it in one, where there is no menu bar.
    PlainMenu {
        id: more
        touch: true
        Entry { action: newFile }
        Entry { action: newClass }
        Entry { action: openFile }
        Entry { action: openFolder }
        Entry { icon.name: "code"; text: qsTr("Files of %1").arg(work.folder.split("/").pop()); visible: !side.visible; onTriggered: { drawer.tab = 0; drawer.open() } }
        Entry { action: insertOne }
        Entry { action: save }
        Entry { action: saveCopy }
        Entry { action: saveAll }
        Entry { action: exportIt }
        Entry { action: undo }
        Entry { action: redo }
        Entry { action: find }
        Entry { action: replaceIt }
        Entry { action: findAll }
        Entry { action: toLine }
        Entry { action: tidy }
        Entry { action: autoTidy }
        Entry { action: autoClose }
        Entry { action: larger }
        Entry { action: smaller }
        Entry { action: previewAgain }
        Entry { action: buildCpp; visible: buildCpp.enabled }
        Entry { icon.name: messages.icon.name; tint: messages.checked ? Theme.accent : Theme.faint; text: messages.text; onTriggered: messages.checked = !messages.checked }
        Entry { action: manual }
    }

    // The menu of a place in the text: a right click, or a long press.
    PlainMenu {
        id: editMenu
        objectName: "editMenu"
        touch: window.mobile
        Row { // what one needs most, within reach
            visible: window.mobile
            height: visible ? 58 : 0
            leftPadding: 4
            Repeater {
                model: [cut, copy, paste, selectAll]
                Tool {
                    id: quick
                    required property Action modelData
                    width: (editMenu.width - 8) / 4
                    height: 56
                    leftPadding: 2; rightPadding: 2
                    text: modelData === selectAll ? qsTr("All") : modelData.text
                    contentItem: Column {
                        topPadding: 3
                        spacing: 5
                        Pic { anchors.horizontalCenter: parent.horizontalCenter; size: 21; paths: Icons.menu[quick.modelData.icon.name]; color: Theme.text }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: quick.text; color: Theme.text; font.pixelSize: 12 }
                    }
                    enabled: modelData.enabled
                    onClicked: { editMenu.close(); modelData.trigger() }
                }
            }
        }
        PlainMenu.Line { visible: window.mobile; height: visible ? implicitHeight : 0 }
        Entry { icon.name: definition.icon.name; text: qsTr("Go to “%1”").arg(window.spot.word ?? ""); keys: work.keys(definition.shortcut); visible: window.spot.known ?? false; onTriggered: window.goTo(work.goToDefinition(window.spotAt)) }
        Entry {
            icon.name: "color"
            tint: window.spot.color ?? Theme.faint
            text: qsTr("Change Color…")
            visible: !!window.spot.color
            onTriggered: { colors.from = window.spot.colorFrom; colors.to = window.spot.colorTo; colors.selectedColor = window.spot.color; colors.open() }
        }
        Entry { action: undo; keys: work.keys(undo.shortcut) }
        Entry { action: redo; keys: work.keys(redo.shortcut) }
        PlainMenu.Line {}
        Entry { action: cut; keys: work.keys(StandardKey.Cut); visible: !window.mobile }
        Entry { action: copy; keys: work.keys(StandardKey.Copy); visible: !window.mobile }
        Entry { action: paste; keys: work.keys(StandardKey.Paste); visible: !window.mobile }
        Entry { action: deleteIt }
        Entry { action: selectAll; keys: work.keys(StandardKey.SelectAll); visible: !window.mobile }
        Entry { action: selectMore; keys: work.keys(selectMore.shortcut) }
        PlainMenu.Line {}
        PlainMenu {
            title: qsTr("Lines")
            icon.name: "lines"
            touch: window.mobile
            Entry { action: duplicate; keys: work.keys(duplicate.shortcut) }
            Entry { action: deleteLines; keys: work.keys(deleteLines.shortcut) }
            Entry { action: moveUp; keys: work.keys(moveUp.shortcut) }
            Entry { action: moveDown; keys: work.keys(moveDown.shortcut) }
            Entry { action: indent; keys: work.keys(indent.shortcut) }
            Entry { action: outdent; keys: work.keys(outdent.shortcut) }
        }
        PlainMenu {
            id: into
            icon.name: "wrap"
            title: window.spot.object ? qsTr("Put %1 into").arg(window.spot.object) : qsTr("Put into")
            touch: window.mobile
            enabled: window.page && !!window.spot.object // not visible: that would open it
            Repeater {
                model: ["Item", "Rectangle", "Column", "Row", "ColumnLayout", "RowLayout", "Pane", "ScrollView"]
                Entry { required property string modelData; touch: window.mobile; paths: Icons.paths[modelData]; tint: Icons.color(["Pane"].includes(modelData) ? "Panels and messages" : modelData === "Rectangle" ? "Shapes and pictures" : "Layout"); text: modelData; onTriggered: window.selectPart(work.wrap(window.spotAt, modelData)) }
            }
        }
        Entry { action: comment; keys: work.keys(comment.shortcut) }
        Entry { action: tidy; keys: work.keys(tidy.shortcut) }
        Entry { icon.name: renameIt.icon.name; text: qsTr("Rename “%1”…").arg(window.spot.word ?? ""); keys: work.keys(renameIt.shortcut); visible: !!window.spot.word; onTriggered: { editor.cursorPosition = window.spotAt; window.renameSpot() } }
        PlainMenu.Line {}
        Entry { action: complete; keys: work.keys(complete.shortcut); visible: window.page || window.cpp }
        Entry { action: insertOne; keys: work.keys(insertOne.shortcut); visible: window.page }
        Entry { action: addProperty; visible: window.cpp }
        Entry { action: addFunction; visible: window.cpp }
        Entry { action: addSignal; visible: window.cpp }
        Entry { action: other; keys: work.keys(other.shortcut); visible: window.cpp }
        PlainMenu.Line {}
        Entry { action: find; keys: work.keys(find.shortcut) }
        Entry { action: replaceIt; keys: work.keys(replaceIt.shortcut) }
        Entry { icon.name: findAll.icon.name; text: window.spot.word ? qsTr("Find “%1” in All Files").arg(window.spot.word) : findAll.text; keys: work.keys(findAll.shortcut); onTriggered: everywhere.show(window.spot.word || "") }
        Entry { action: toLine; keys: work.keys(toLine.shortcut) }
        PlainMenu.Line {}
        Entry { icon.name: helpHere.icon.name; text: qsTr("Help on %1").arg(window.spot.type ?? ""); keys: work.keys(helpHere.shortcut); visible: !!window.spot.type; onTriggered: Qt.openUrlExternally(work.helpFor(window.spot.type)) }
        Entry { action: previewThis; keys: work.keys(previewThis.shortcut) }
    }
    // Of a file or a folder in the list, or of the folder itself, whose path is empty.
    PlainMenu {
        id: fileMenu
        objectName: "fileMenu"
        property string path
        property bool folder
        readonly property bool top: path === ""
        readonly property string whole: top ? work.folder : work.folder + "/" + path
        readonly property string into: folder ? path : path.split("/").slice(0, -1).join("/")
        touch: window.mobile
        Entry { icon.name: "document-code"; text: qsTr("Open"); visible: !fileMenu.folder; onTriggered: work.openName(fileMenu.path) }
        Entry { icon.name: previewThis.icon.name; text: qsTr("Preview"); visible: !fileMenu.folder && fileMenu.path.endsWith(".qml"); onTriggered: { work.openName(fileMenu.path); previewThis.trigger() } }
        Entry { icon.name: newFile.icon.name; text: qsTr("New File Here…"); onTriggered: starters.show(fileMenu.into) }
        Entry { icon.name: newClass.icon.name; text: qsTr("New C++ Class Here…"); onTriggered: starters.show(fileMenu.into, true) }
        Entry { icon.name: "folder-new"; text: qsTr("New Folder Here…"); onTriggered: window.newFolder(fileMenu.into) }
        PlainMenu.Line { visible: !fileMenu.top; height: visible ? implicitHeight : 0 }
        Entry { icon.name: renameIt.icon.name; text: qsTr("Rename…"); visible: !fileMenu.top; onTriggered: window.renameFile(fileMenu.path, fileMenu.folder) }
        Entry { icon.name: duplicate.icon.name; text: qsTr("Duplicate…"); visible: !fileMenu.folder; onTriggered: window.duplicateFile(fileMenu.path) }
        Entry { icon.name: "user-trash"; tint: Theme.bad; text: work.canTrash ? qsTr("Move to Trash…") : qsTr("Delete…"); visible: !fileMenu.top; onTriggered: window.deleteFile(fileMenu.path, fileMenu.folder) }
        PlainMenu.Line {}
        Entry { icon.name: "folder-alone"; text: qsTr("Open This Folder Alone"); visible: fileMenu.folder && !fileMenu.top; onTriggered: window.start(work.url(fileMenu.whole)) }
        Entry { action: findAll; visible: fileMenu.top }
        Entry { action: exportIt; visible: fileMenu.top }
        Entry { icon.name: "path"; text: qsTr("Copy Path"); onTriggered: work.copyText(fileMenu.whole) }
        Entry { icon.name: "folder-open"; text: Qt.platform.os === "osx" ? qsTr("Show in Finder") : qsTr("Show in Folder"); visible: !window.mobile; onTriggered: work.showInFolder(fileMenu.whole) }
    }
    PlainMenu {
        id: tabMenu
        objectName: "tabMenu"
        property File file
        touch: window.mobile
        Entry { icon.name: save.icon.name; text: save.text; enabled: tabMenu.file?.modified ?? false; onTriggered: work.save(tabMenu.file) }
        Entry { icon.name: saveCopy.icon.name; text: saveCopy.text; onTriggered: window.saveAs(tabMenu.file) }
        Entry { icon.name: previewThis.icon.name; text: qsTr("Preview"); enabled: tabMenu.file?.name.endsWith(".qml") ?? false; onTriggered: { work.show(tabMenu.file); previewThis.trigger() } }
        PlainMenu.Line {}
        Entry { icon.name: closeIt.icon.name; text: qsTr("Close"); onTriggered: window.closeFile(tabMenu.file) }
        Entry { icon.name: "close-others"; text: qsTr("Close Others"); enabled: work.files.some(f => f !== tabMenu.file && !f.modified); onTriggered: work.closeOthers(tabMenu.file) }
        PlainMenu.Line {}
        Entry { icon.name: renameIt.icon.name; text: qsTr("Rename…"); enabled: !!tabMenu.file && work.names.includes(work.relative(tabMenu.file.path)); onTriggered: window.renameFile(work.relative(tabMenu.file.path), false) }
        Entry { icon.name: "path"; text: qsTr("Copy Path"); onTriggered: work.copyText(tabMenu.file.path) }
        Entry { icon.name: "folder-open"; text: Qt.platform.os === "osx" ? qsTr("Show in Finder") : qsTr("Show in Folder"); visible: !window.mobile; onTriggered: work.showInFolder(tabMenu.file.path) }
    }
    PlainMenu {
        id: toolMenu
        objectName: "toolMenu"
        property var tool: ({})
        touch: window.mobile
        Entry { icon.name: insertOne.icon.name; text: qsTr("Insert"); enabled: !!work.current; onTriggered: { window.insertTool(toolMenu.tool.index); drawer.close() } }
        Entry { icon.name: copy.icon.name; text: qsTr("Copy Its Code"); onTriggered: work.copyText(work.componentCode(toolMenu.tool.index)) }
        Entry { icon.name: helpHere.icon.name; text: qsTr("Help on %1").arg(toolMenu.tool.name ?? ""); visible: work.helpFor(toolMenu.tool.name ?? "") !== ""; onTriggered: Qt.openUrlExternally(work.helpFor(toolMenu.tool.name)) }
    }
    PlainMenu {
        id: messageMenu
        objectName: "messageMenu"
        property int row
        property bool inFile
        touch: window.mobile
        Entry { icon.name: toLine.icon.name; text: qsTr("Go to Its Line"); enabled: messageMenu.inFile; onTriggered: window.goTo(work.goToMessage(messageMenu.row)) }
        Entry { icon.name: copy.icon.name; text: qsTr("Copy"); onTriggered: work.copyText(work.messages.textAt(messageMenu.row)) }
        Entry { icon.name: "edit-duplicate"; text: qsTr("Copy All"); onTriggered: work.messages.copy() }
        Entry { icon.name: "edit-clear"; text: qsTr("Clear"); onTriggered: work.messages.clear() }
    }

    NewFile {
        id: starters
        work: work
        onCreated: if (window.page) window.preview(work.current)
        onUsed: (name, position) => { editor.cursorPosition = work.insertClass(name, position) }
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
                    contentItem: Pic { size: 20; paths: Icons.menu["lines"]; color: Theme.text }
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
                        function menu() { tabMenu.file = modelData; tabMenu.popup(tab, 0, height + 4) }
                        onPressAndHold: menu()
                        TapHandler { acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad; acceptedButtons: Qt.RightButton; onTapped: tab.menu() }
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
                    enabled: window.page || window.cpp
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
                    // With C++ in the editor it's about the page before
                    readonly property bool here: work.previewed === work.current?.path || (!window.page && work.previewed !== "")
                    strong: !work.running || work.hidden || !here
                    text: work.running && !strong ? qsTr("Stop") : qsTr("Preview")
                    enabled: !!work.current
                    onClicked: {
                        window.started = true
                        if (work.running && work.hidden && here)
                            work.showPreview()
                        else if (strong)
                            window.preview(work.current)
                        else
                            work.stopPreview()
                    }
                }
            }

            GridLayout {
                id: finder
                objectName: "finder"
                property bool replacing: false
                function show(replace) {
                    visible = true
                    replacing = !!replace
                    if (editor.selectedText && !editor.selectedText.includes("\u2029"))
                        what.text = editor.selectedText
                    found.text = ""
                    what.selectAll()
                    what.forceActiveFocus()
                }
                function hide() { visible = false; editor.forceActiveFocus() }
                component Line: TextField {
                    id: line
                    Layout.fillWidth: true
                    color: Theme.text
                    placeholderTextColor: Theme.faint
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    background: Rectangle { radius: 7; color: Theme.side; border.color: line.activeFocus ? Theme.accent : Theme.line }
                    Keys.onEscapePressed: finder.hide()
                }
                visible: false
                columns: 2
                Layout.fillWidth: true
                Layout.margins: 6
                Layout.topMargin: 0
                Line {
                    id: what
                    objectName: "findWhat"
                    placeholderText: qsTr("Find")
                    onTextEdited: { editor.deselect(); window.findNext(false) }
                    Keys.onReturnPressed: e => window.findNext(e.modifiers & Qt.ShiftModifier)
                }
                RowLayout {
                    spacing: 0
                    Label { id: found; objectName: "found"; visible: text !== ""; color: Theme.faint; rightPadding: 6 }
                    Tool { id: exact; text: "Aa"; checkable: true; leftPadding: 8; rightPadding: 8; onClicked: { editor.deselect(); window.findNext(false) } ToolTip.visible: hovered; ToolTip.delay: 600; ToolTip.text: qsTr("Capitals as written") }
                    Tool { id: whole; text: "|ab|"; checkable: true; leftPadding: 8; rightPadding: 8; onClicked: { editor.deselect(); window.findNext(false) } ToolTip.visible: hovered; ToolTip.delay: 600; ToolTip.text: qsTr("Whole words only") }
                    Tool { text: "‹"; Accessible.name: findBack.text; onClicked: window.findNext(true) }
                    Tool { text: "›"; Accessible.name: findOn.text; onClicked: window.findNext(false) }
                    Tool { text: qsTr("Done"); onClicked: finder.hide() }
                }
                Line {
                    id: withWhat
                    objectName: "replaceWith"
                    visible: finder.replacing
                    placeholderText: qsTr("Replace with")
                    Keys.onReturnPressed: window.replaceOne()
                }
                RowLayout {
                    visible: finder.replacing
                    spacing: 0
                    Tool { text: qsTr("Replace"); enabled: what.text !== ""; onClicked: window.replaceOne() }
                    Tool { text: qsTr("Replace All"); enabled: what.text !== ""; onClicked: window.replaceAll() }
                }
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
                        // The menu here has more than Android's own, which would come up with it
                        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhNoEditMenu
                        leftPadding: numbers.width + 22
                        topPadding: 8
                        bottomPadding: 8
                        background: null
                        onCursorPositionChanged: { work.rememberCursor(cursorPosition); suggestions.moved() }
                        onTextEdited: suggestions.edited()
                        onPreeditTextChanged: suggestions.edited()
                        onActiveFocusChanged: if (!activeFocus) suggestions.close()
                        // By the keyboard. Qt gives a text the cursor's place here, for a click as well
                        ContextMenu.menu: editMenu
                        ContextMenu.onRequested: { suggestions.close(); window.lookAtCursor() }
                        TapHandler {
                            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                            acceptedButtons: Qt.RightButton
                            onTapped: at => {
                                suggestions.close()
                                editor.forceActiveFocus()
                                window.lookAt(editor.positionAt(at.position.x, at.position.y))
                                editMenu.popup(editor, at.position.x, at.position.y)
                            }
                        }
                        PointHandler { id: touched; onActiveChanged: if (!active) later.restart() }
                        TapHandler { // a finger: the word there is selected, unless it's in what is selected already
                            id: finger
                            property point was
                            property point keep
                            acceptedDevices: PointerDevice.TouchScreen
                            onPressedChanged: {
                                if (pressed) {
                                    was = Qt.point(editor.selectionStart, editor.selectionEnd)
                                    keep = Qt.point(0, 0)
                                } else if (keep.y > keep.x) { // the text takes the end of it for a tap
                                    const k = keep
                                    Qt.callLater(() => editor.select(k.x, k.y))
                                }
                            }
                            onLongPressed: {
                                const at = editor.positionAt(point.position.x, point.position.y), x = point.position.x
                                suggestions.close()
                                // Android selects the word by itself, a moment later
                                held.at = at
                                held.x = x
                                held.restart()
                            }
                        }
                        Timer {
                            id: held
                            property int at
                            property real x
                            interval: 60
                            onTriggered: {
                                const s = finger.was
                                window.spot = work.at(at)
                                window.spotAt = at
                                if (at >= s.x && at <= s.y && s.y > s.x)
                                    editor.select(s.x, s.y)
                                else if (window.spot.word)
                                    editor.select(window.spot.from, window.spot.to)
                                else
                                    editor.cursorPosition = at
                                finger.keep = Qt.point(editor.selectionStart, editor.selectionEnd)
                                const line = editor.positionToRectangle(at)
                                editMenu.popup(editor, x + 12, line.y + line.height + 26)
                            }
                        }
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
                                finder.hide()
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
                onMenu: (item, row, inFile) => { messageMenu.row = row; messageMenu.inFile = inFile; messageMenu.popup(item, 24, item.height) }
            }

            // What's wrong, or that all is well
            Rectangle {
                id: status
                readonly property bool building: work.cpp === Workspace.CppBuilding || work.cpp === Workspace.CppPreparing
                readonly property bool trouble: !work.problem && !building && !!work.messages.trouble // it may be about what is being built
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
                        : work.cpp === Workspace.CppBuilding ? qsTr("Building the C++…")
                        : work.cpp === Workspace.CppPreparing ? qsTr("Unpacking the compiler. This is only once…")
                        : work.hidden ? qsTr("%1 is in the preview, which is out of sight.").arg(work.previewed.split("/").pop())
                        : work.running && work.standIns ? qsTr("%1 is in the preview, with stand-ins for the C++. %2").arg(work.previewed.split("/").pop()).arg(work.cppMissing ? work.cppMissing + "." : "")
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
                onPickedOwn: does => { both.picked(); window.insertOwn(does) }
                onMenu: (item, tool) => { toolMenu.tool = tool; toolMenu.popup(item, 24, item.height) }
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
            Tool { id: all; text: "⋯"; Accessible.name: qsTr("More"); leftPadding: 8; rightPadding: 8; contentItem: Pic { size: 18; paths: Icons.menu["more"]; color: Theme.text } onClicked: window.menuForFile(all, "", true) }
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
                onPressAndHold: window.menuForFile(entry, it.path, it.folder)
                TapHandler { acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad; acceptedButtons: Qt.RightButton; onTapped: window.menuForFile(entry, entry.it.path, entry.it.folder) }
                contentItem: RowLayout {
                    spacing: 8
                    Pic {
                        paths: !entry.it.folder ? Icons.file(entry.text) : Icons.paths[list.closed[entry.it.path] ? "folder" : "folder, open"]
                        color: entry.it.folder ? Theme.accent : entry.text.endsWith(".qml") ? Icons.color("Buttons") : work.isCode(entry.text) ? Icons.color("Shapes and pictures") : Icons.color("Text")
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
