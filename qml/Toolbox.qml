pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Facet

// Components by group. A click writes one into the text.
ColumnLayout {
    id: box
    required property Workspace work
    required property bool touch
    property var open: touch ? {} : { [work.toolbox[0]?.group]: true } // on a phone, all the groups first
    signal picked(int index)
    signal pickedOwn(string does) // the first group: see ownTools
    signal menu(Item item, var tool)

    readonly property bool page: (work.current?.name ?? ".qml").endsWith(".qml")
    readonly property var rows: {
        const r = [], sought = search.text.trim().toLowerCase()
        let group = ""
        for (const t of work.ownTools.concat(page ? work.toolbox : [])) {
            if (sought) {
                if ((t.name + " " + t.about + " " + t.group).toLowerCase().includes(sought))
                    r.push(t)
                continue
            }
            if (t.group !== group) {
                group = t.group
                r.push({ head: group })
            }
            if (open[group] || !page)
                r.push(t)
        }
        return r
    }
    function take(t) { t.does ? pickedOwn(t.does) : picked(t.index) }
    spacing: 0

    TextField {
        id: search
        Layout.fillWidth: true
        Layout.margins: 8
        placeholderText: qsTr("Search")
        color: Theme.text
        placeholderTextColor: Theme.faint
        inputMethodHints: Qt.ImhNoPredictiveText
        background: Rectangle { radius: 7; color: Theme.window; border.color: search.activeFocus ? Theme.accent : Theme.line }
        Keys.onEscapePressed: clear()
        onAccepted: if (box.rows.length && text) box.take(box.rows[0])
    }
    ListView {
        id: view
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        leftMargin: 6
        model: box.rows.length
        ScrollBar.vertical: ScrollBar {}
        delegate: Tool {
            id: row
            required property int index
            readonly property var entry: box.rows[index] ?? {}
            readonly property bool head: !!entry.head
            width: ListView.view.width - 12
            implicitHeight: head ? (box.touch ? 44 : 32) : (box.touch ? 54 : 44)
            text: head ? entry.head : entry.name ?? ""
            leftPadding: 8
            onPressAndHold: if (!head && !entry.does) box.menu(row, entry)
            TapHandler { acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad; acceptedButtons: Qt.RightButton; enabled: !row.head && !row.entry.does; onTapped: box.menu(row, row.entry) }
            onClicked: {
                if (!head) {
                    box.take(entry)
                    return
                }
                box.open = Object.assign({}, box.open, { [entry.head]: !box.open[entry.head] })
            }
            contentItem: Item {
                Text {
                    id: arrow
                    visible: row.head
                    anchors.verticalCenter: parent.verticalCenter
                    text: "›"
                    rotation: box.open[row.entry.head] ? 90 : 0
                    color: Theme.faint
                    font.pixelSize: 16
                }
                Pic {
                    id: pic
                    x: row.head ? 16 : 22
                    anchors.verticalCenter: parent.verticalCenter
                    size: row.head ? 18 : 22
                    paths: row.head ? Icons.group(row.entry.head) : row.entry.does ? Icons.classes[row.entry.picture] ?? Icons.menu[row.entry.does] : Icons.component(row.entry.name ?? "", row.entry.group ?? "")
                    color: Icons.color(row.entry.head ?? row.entry.group ?? "")
                }
                Column {
                    anchors { left: pic.right; leftMargin: 10; right: parent.right; verticalCenter: parent.verticalCenter }
                    Text {
                        width: parent.width
                        text: row.text
                        color: Theme.text
                        font.weight: row.head ? Font.DemiBold : Font.Normal
                        elide: Text.ElideRight
                    }
                    Text {
                        visible: !row.head
                        width: parent.width
                        text: row.entry.about ?? ""
                        color: Theme.faint
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }
                }
            }
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 20
            visible: view.count === 0
            text: qsTr("Nothing like that")
            color: Theme.faint
        }
    }
}
