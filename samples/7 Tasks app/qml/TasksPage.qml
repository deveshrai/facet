import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Page {
    id: page
    property var tasks: []
    signal addRequested(string text)
    signal toggleRequested(int index)
    signal removeRequested(int index)

    footer: Pane {
        RowLayout {
            anchors.fill: parent
            TextField {
                id: field
                placeholderText: "What is to be done?"
                Layout.fillWidth: true
                onAccepted: {
                    page.addRequested(text)
                    clear()
                }
            }
        }
    }

    ListView {
        anchors.fill: parent
        clip: true
        model: page.tasks
        delegate: TaskRow {
            required property var modelData
            required property int index
            width: ListView.view.width
            task: modelData.text
            done: modelData.done
            onToggleRequested: page.toggleRequested(index)
            onRemoveRequested: page.removeRequested(index)
        }
    }
}
