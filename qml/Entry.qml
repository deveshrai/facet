import QtQuick
import QtQuick.Controls.Basic
import Facet

// A line in a menu, with its keys.
MenuItem {
    id: entry
    property string keys
    property bool touch: menu?.touch ?? false
    // From the action, or the menu it opens. Other pictures can be given as they are.
    property var paths: Icons.menu[icon.name || (subMenu?.icon.name ?? "")] ?? ["", ""]
    property color tint: Theme.faint
    implicitHeight: visible ? (touch ? 44 : 28) : 0
    implicitWidth: label.implicitWidth + (hint.text ? hint.implicitWidth + 28 : 0) + 74
    contentItem: Item {
        Pic {
            id: pic
            x: 6
            anchors.verticalCenter: parent.verticalCenter
            size: entry.touch ? 20 : 17
            paths: entry.paths
            color: entry.checkable && entry.checked ? Theme.accent : entry.tint
            opacity: entry.enabled ? 1 : 0.4
        }
        Text {
            id: label
            anchors { left: pic.right; leftMargin: entry.touch ? 14 : 10; right: hint.left; verticalCenter: parent.verticalCenter }
            text: entry.text
            color: Theme.text
            opacity: entry.enabled ? 1 : 0.4
            elide: Text.ElideRight
        }
        Text {
            id: hint
            anchors { right: parent.right; rightMargin: 6; verticalCenter: parent.verticalCenter }
            text: entry.subMenu ? "›" : entry.touch ? "" : entry.keys
            color: Theme.faint
            opacity: entry.enabled ? 1 : 0.4
        }
    }
    indicator: null
    arrow: null
    background: Rectangle { x: 4; width: entry.width - 8; height: entry.height; radius: 6; color: entry.highlighted || entry.down ? Theme.chosen : "transparent" }
}
