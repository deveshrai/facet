import QtQuick
import QtQuick.Controls.Basic
import Facet

// A flat button that leaves the keyboard with the text.
AbstractButton {
    id: tool
    property bool strong: false
    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    padding: 7
    leftPadding: 12
    rightPadding: 12
    opacity: enabled ? 1 : 0.4
    contentItem: Text {
        text: tool.text
        color: tool.strong ? "#0b1015" : Theme.text
        font.weight: tool.strong ? Font.DemiBold : Font.Normal
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 7
        color: tool.strong ? Qt.lighter(Theme.accent, tool.hovered ? 1.15 : 1)
             : tool.checked || tool.down ? Theme.chosen : tool.hovered ? Qt.alpha(Theme.chosen, 0.6) : "transparent"
    }
}
