import QtQuick
import QtQuick.Controls.Basic
import Facet

// A menu in Facet's colors, that scrolls when the window is low.
Menu {
    id: menu
    property bool touch: false
    popupType: Popup.Item
    modal: touch // a tap beside it closes it, and does nothing else: what is selected stays
    dim: false
    // It would begin where it was left
    onAboutToShow: { currentIndex = -1; contentItem.positionViewAtBeginning(); hadKeys = Qt.inputMethod.visible }
    // An on-screen keyboard goes with the focus. It comes back if it was there.
    property bool hadKeys: false
    onClosed: if (hadKeys && touch) Qt.callLater(() => Qt.inputMethod.show())
    onOpened: contentItem.positionViewAtBeginning()
    delegate: Entry {}
    topPadding: 5
    bottomPadding: 5
    // Clear of the system's bars
    readonly property var bars: parent?.Window.contentItem?.SafeArea.margins ?? { top: 0, bottom: 0, left: 0, right: 0 }
    topMargin: 6 + bars.top
    bottomMargin: 6 + Math.max(bars.bottom, keys())
    leftMargin: 6 + bars.left
    rightMargin: 6 + bars.right
    overlap: -2
    width: Math.min(parent?.Window.width - 12 || 260, Math.max(touch ? 240 : 200, widest()))
    height: Math.min(implicitHeight, (parent?.Window.height ?? 600) - topMargin - bottomMargin)
    background: Rectangle { color: Theme.side; border.color: Theme.line; radius: 10 }

    function widest() {
        let w = 0
        for (let i = 0; i < count; ++i)
            w = Math.max(w, itemAt(i)?.implicitWidth ?? 0)
        return w
    }
    // What an on-screen keyboard covers
    function keys() { return Qt.inputMethod.visible ? Qt.inputMethod.keyboardRectangle.height : 0 }

    component Line: MenuSeparator {
        padding: 5
        contentItem: Rectangle { implicitHeight: 1; color: Theme.line }
    }
}
