import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Facet

// Asks for a name or a number. `then` gets it, and answers with what's wrong, or with nothing.
Popup {
    id: popup
    property string title
    property string button
    property string note
    property string choice // a box to tick, if there is one
    property alias chosen: box.checked
    property bool number: false
    property var then
    property string wrong

    function ask(what) {
        title = what.title
        button = what.button
        note = what.note ?? ""
        choice = what.choice ?? ""
        chosen = true
        number = what.number ?? false
        then = what.then
        wrong = ""
        open()
        field.text = what.text ?? ""
        field.forceActiveFocus()
        // The name without its ending
        const dot = field.text.lastIndexOf(".")
        field.select(0, dot > 0 ? dot : field.text.length)
    }
    function accept() {
        Qt.inputMethod.commit()
        wrong = then(field.text, box.checked) ?? ""
        if (!wrong)
            close()
    }

    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: Math.max(12, Math.min(120, (parent.height - height) / 3))
    width: Math.min(parent.width - 24, 420)
    modal: true
    focus: true // for Back and Escape
    padding: 16
    background: Rectangle { color: Theme.window; border.color: Theme.line; radius: 14 }
    contentItem: ColumnLayout {
        spacing: 12
        Label { Layout.fillWidth: true; text: popup.title; color: Theme.text; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
        TextField {
            id: field
            objectName: "askField"
            Layout.fillWidth: true
            color: Theme.text
            inputMethodHints: popup.number ? Qt.ImhDigitsOnly : Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
            background: Rectangle { radius: 7; color: Theme.side; border.color: field.activeFocus ? Theme.accent : Theme.line }
            onTextEdited: popup.wrong = ""
            onAccepted: popup.accept()
        }
        CheckBox {
            id: box
            visible: popup.choice !== ""
            Layout.fillWidth: true
            text: popup.choice
            palette { base: Theme.side; text: Theme.accent; mid: Theme.line; light: Theme.side; windowText: Theme.text }
            contentItem: Text { leftPadding: box.indicator.width + 8; text: box.text; color: Theme.text; wrapMode: Text.Wrap; verticalAlignment: Text.AlignVCenter }
        }
        Label {
            Layout.fillWidth: true
            visible: text !== ""
            text: popup.wrong || popup.note
            color: popup.wrong ? Theme.bad : Theme.faint
            wrapMode: Text.Wrap
        }
        RowLayout {
            Item { Layout.fillWidth: true }
            Tool { text: qsTr("Cancel"); onClicked: popup.close() }
            Tool { strong: true; text: popup.button; enabled: field.text !== ""; onClicked: popup.accept() }
        }
    }
}
