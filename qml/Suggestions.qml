pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Facet

// What could be meant, below the cursor while one types. The text keeps the keyboard.
Popup {
    id: popup
    objectName: "suggestions"
    required property Workspace work
    required property TextArea editor
    required property Item area // it stays in there
    required property bool touch
    readonly property var offers: list.model ?? []
    property int from: 0
    property string written
    property bool typed: false
    property bool busy: false

    function edited() {
        if (!busy) {
            typed = true
            Qt.callLater(popup.look)
        }
    }
    function moved() {
        if (visible && !busy)
            Qt.callLater(popup.look)
    }
    function look() {
        if (typed)
            suggest(false)
        else
            close()
        typed = false
    }
    function suggest(asked) {
        const at = editor.cursorPosition
        wanted = asked
        const o = editor.activeFocus && editor.selectionStart === editor.selectionEnd ? work.offers(at, editor.preeditText, asked) : {}
        const before = editor.getText(at - 1, at) + editor.preeditText
        // Without a letter yet: only after a dot, or where there are a few values to choose from
        if (!o.list?.length || (!asked && o.written === "" && !o.open && !before.endsWith(".") && (o.sure || editor.getText(at - 2, at) !== ": "))) {
            close()
            return
        }
        from = o.from
        written = o.written
        list.model = o.list
        list.currentIndex = o.sure || asked ? 0 : -1
        list.positionViewAtBeginning()
        place()
        open()
    }
    // The compiler has answered. If the cursor went elsewhere meanwhile, it was about another place.
    property bool wanted: false
    Connections {
        target: popup.work
        function onHintsReady() {
            if (popup.editor.activeFocus && !popup.busy)
                popup.suggest(popup.wanted)
        }
    }
    Connections { // the preview opens beside it, or the keyboard closes
        target: popup.area
        function onWidthChanged() { if (popup.opened) popup.place() }
        function onHeightChanged() { if (popup.opened) popup.place() }
    }
    function place() {
        const r = editor.mapToItem(area, editor.positionToRectangle(Math.min(from, editor.length)))
        const line = editor.cursorRectangle.height
        const keys = Qt.inputMethod.visible ? Qt.inputMethod.keyboardRectangle.height : 0
        const covered = Math.max(0, area.mapToItem(null, 0, area.height).y - (area.Window.height - keys))
        const below = area.height - covered - r.y - line, above = r.y
        const wanted = Math.min(list.count, touch ? 6 : 10) * list.row + 8
        const up = below < Math.min(wanted, 4 * list.row) && above > below
        height = Math.max(list.row + 8, Math.min(wanted, (up ? above : below) - 6))
        width = Math.min(touch ? 340 : 400, area.width - 12)
        x = Math.max(6, Math.min(r.x - 34, area.width - width - 6))
        y = up ? r.y - height - 3 : r.y + line + 3
    }
    function take(index) {
        const offer = list.model[index]
        busy = true
        Qt.inputMethod.commit() // what an on-screen keyboard is still composing
        editor.cursorPosition = work.take(from, from + written.length, offer)
        busy = false
        typed = false
        close()
        Qt.callLater(() => popup.suggest(false)) // anchors. goes on
    }
    // Whether the key was meant for the list.
    function key(e) {
        if (visible && typed) // it comes right after a letter
            look()
        if (!visible)
            return false
        const page = Math.max(1, Math.floor(list.height / list.row) - 1)
        const by = { [Qt.Key_Down]: 1, [Qt.Key_Up]: -1, [Qt.Key_PageDown]: page, [Qt.Key_PageUp]: -page }[e.key]
        if (by && !(e.modifiers & ~Qt.KeypadModifier)) {
            const n = list.currentIndex + by
            list.currentIndex = Math.abs(by) > 1 ? Math.max(0, Math.min(n, list.count - 1)) : (n + list.count) % list.count
            return true
        }
        if (e.key === Qt.Key_Escape) {
            close()
            return true
        }
        if (e.key !== Qt.Key_Return && e.key !== Qt.Key_Enter && e.key !== Qt.Key_Tab)
            return false
        const offer = list.model[list.currentIndex]
        if (!offer || (offer.insert === written && !offer.module)) { // it's there already
            close()
            return false
        }
        take(list.currentIndex)
        return true
    }

    parent: area
    popupType: Popup.Item
    focus: false
    closePolicy: Popup.NoAutoClose
    padding: 4
    background: Rectangle { color: "#141b23"; border.color: "#2d3946"; radius: 8 }

    contentItem: ListView {
        id: list
        readonly property int row: popup.touch ? 40 : 26
        clip: true
        currentIndex: 0
        highlightMoveDuration: 0
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        delegate: Rectangle {
            id: entry
            required property var modelData
            required property int index
            readonly property var look: ({ property: ["p", "#82aaff"], handler: ["⚡", "#f2b36b"], method: ["ƒ", "#c792ea"], type: ["T", "#4fd1c5"], value: ["=", "#9ad29a"],
                                           id: ["#", "#e3e8ee"], word: ["w", "#c792ea"], module: ["m", "#4fd1c5"], color: ["■", modelData.name] })[modelData.kind]
            width: ListView.view.width
            height: list.row
            radius: 5
            color: ListView.isCurrentItem ? "#2b5f73" : over.hovered ? "#1f2b37" : "transparent"
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.name
            HoverHandler { id: over }
            TapHandler { onTapped: popup.take(entry.index) }
            Text {
                id: sign
                x: 6
                width: 18
                anchors.verticalCenter: parent.verticalCenter
                horizontalAlignment: Text.AlignHCenter
                text: entry.look[0]
                color: entry.look[1]
                font.pixelSize: 13
            }
            Text {
                id: name
                anchors { left: sign.right; leftMargin: 6; verticalCenter: parent.verticalCenter }
                width: Math.min(implicitWidth, parent.width - 40)
                text: entry.modelData.name
                color: "#e3e8ee"
                elide: Text.ElideRight
                font.family: popup.editor.font.family
                font.pixelSize: popup.touch ? 15 : 13
            }
            Text {
                anchors { left: name.right; leftMargin: 14; right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
                horizontalAlignment: Text.AlignRight
                text: entry.modelData.detail
                color: "#8593a1"
                elide: Text.ElideRight
                font.pixelSize: 12
            }
        }
    }
}
