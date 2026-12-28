import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtCore

ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: "Tasks"

    property var tasks: [
        { text: "Water the plants", done: false },
        { text: "Learn QML", done: true }
    ]
    readonly property int left: tasks.filter(task => !task.done).length

    function add(text) {
        if (text.trim() !== "")
            tasks = [...tasks, { text: text.trim(), done: false }]
    }
    function toggle(index) {
        tasks = tasks.map((task, i) => i === index ? { text: task.text, done: !task.done } : task)
    }
    function remove(index) {
        tasks = tasks.filter((task, i) => i !== index)
    }

    Settings {
        id: settings
        category: "tasks"
        property string saved
    }
    Component.onCompleted: if (settings.saved) tasks = JSON.parse(settings.saved)
    onTasksChanged: settings.saved = JSON.stringify(tasks)
    Material.theme: Material.System
    Material.accent: "#1f8fb3"
    Material.primary: "#1f6f8b"

    header: ToolBar {
        Label {
            anchors.centerIn: parent
            text: window.left > 0 ? window.title + " (" + window.left + ")" : window.title
            color: "white"
            font.pixelSize: 20
        }
    }

    footer: Pane {
        RowLayout {
            anchors.fill: parent

            TextField {
                id: field
                placeholderText: "What is to be done?"
                Layout.fillWidth: true
                onAccepted: addButton.clicked()
            }
            RoundButton {
                id: addButton
                text: "+"
                highlighted: true
                enabled: field.text.trim() !== ""
                onClicked: {
                    window.add(field.text)
                    field.clear()
                }
            }
        }
    }

    ListView {
        id: list
        anchors.fill: parent
        clip: true
        model: window.tasks

        Label {
            anchors.centerIn: parent
            visible: list.count === 0
            text: "Nothing to do"
            opacity: 0.5
        }

        delegate: TaskRow {
            required property var modelData
            required property int index
            width: ListView.view.width
            task: modelData.text
            done: modelData.done
            onToggleRequested: window.toggle(index)
            onRemoveRequested: window.remove(index)
        }
    }
}
