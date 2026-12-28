import QtQuick
import QtQuick.Controls.Material
import TasksApp

ApplicationWindow {
    width: 390
    height: 844
    visible: true
    title: "Tasks"
    Material.theme: Material.System

    TaskStore { id: store }

    TasksPage {
        anchors.fill: parent
        tasks: store.tasks
        onAddRequested: text => store.add(text)
        onToggleRequested: index => store.toggle(index)
        onRemoveRequested: index => store.remove(index)
    }
}
