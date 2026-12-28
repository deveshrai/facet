# Tutorial 3: a task list

*About 30 minutes. After [tutorial 2](2-profile-card.md).*

An app that remembers: you write tasks, check them off and swipe them away, and they're there again the next time. It's
about lists of data, the most common thing in apps.

<!-- samples: 3 Task list -->

<img src="../pictures/t3-end.png" width="300" alt="The task list">

## 1. The window

Make a folder `Tasks`, open it, and make a new file called `Main` from *App window* or *Blank*. Then replace all of it:

<!-- file: Main.qml -->
```qml
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: "Tasks"
    Material.theme: Material.System
    Material.accent: "#1f8fb3"
    Material.primary: "#1f6f8b"

    header: ToolBar {
        Label {
            anchors.centerIn: parent
            text: window.title
            color: "white"
            font.pixelSize: 20
        }
    }
}
```

The pages before began with a `Rectangle`, and Facet put a window around them. An `ApplicationWindow` is a window by
itself, with a place for a title bar (`header`) and one at the bottom (`footer`). Apps begin with one. `Material.primary` is the
color of its bars, `Material.accent` the one of buttons and check marks.

## 2. The data

The tasks are a list. Each has a text and whether it's done. Below `title:`

<!-- change Main.qml: after "title: \"Tasks\"" -->
```qml

    property var tasks: [
        { text: "Water the plants", done: false },
        { text: "Learn QML", done: true }
    ]
    readonly property int left: tasks.filter(task => !task.done).length
```

`var` means: anything. `left` counts the ones that aren't done, and does so again whenever `tasks` is set.

> **`var` or `ListModel`?** Qt also has `ListModel` for data. For designing with Facet, a `var` has an advantage:
> what you've added in the running preview is still there after the next edit. The rows of a `ListModel` begin
> again as they're written in the file. For thousands of rows that change a lot, `ListModel` is quicker.

## 3. The list

Below the header, a `ListView`. It takes a **model**, the data, and a **delegate**, the pattern for one row.

<!-- change Main.qml: after block "header: ToolBar {" -->
```qml

    ListView {
        id: list
        anchors.fill: parent
        clip: true
        model: window.tasks

        delegate: CheckDelegate {
            required property var modelData
            width: ListView.view.width
            text: modelData.text
            checked: modelData.done
        }
    }
```

For each entry the list makes one row, and gives it the entry as `modelData`. `required property` says that the row needs
it. `ListView.view` is the list a row is in.

## 4. Adding and checking off

The data is changed in one place, by functions of the window. Add them below `left`:

<!-- change Main.qml: after "readonly property int left" -->
```qml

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
```

Each makes a *new* list and sets it. `tasks.push(…)` would change the old one, and nobody would notice: a binding looks
again when a property is **set**.

Now a line to write in, at the bottom of the window. Put this above `ListView {`:

<!-- change Main.qml: before "    ListView {" -->
```qml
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

```

And let the rows call `toggle`:

<!-- change Main.qml: replace block "delegate: CheckDelegate {" -->
```qml
        delegate: CheckDelegate {
            required property var modelData
            required property int index
            width: ListView.view.width
            text: modelData.text
            checked: modelData.done
            onClicked: window.toggle(index)
        }
```

Add a few tasks in the preview. Then change the accent color in the code: your tasks stay.

## 5. A row of its own

The row will get more to do, so it gets a file. Make `TaskRow.qml`:

<!-- file: TaskRow.qml -->
```qml
import QtQuick
import QtQuick.Controls.Material

SwipeDelegate {
    id: row
    property string task: "A task"
    property bool done: false
    signal toggleRequested()
    signal removeRequested()

    text: task
    onClicked: toggleRequested()

    contentItem: Label {
        leftPadding: 40
        text: row.task
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        font.strikeout: row.done
        opacity: row.done ? 0.5 : 1
    }
    indicator: CheckBox {
        x: 8
        anchors.verticalCenter: parent.verticalCenter
        checked: row.done
        onToggled: row.toggleRequested()
    }
    swipe.right: Rectangle {
        width: parent.width
        height: parent.height
        color: "#c0392b"
        Label {
            anchors { right: parent.right; rightMargin: 20; verticalCenter: parent.verticalCenter }
            text: "Delete"
            color: "white"
        }
    }
    swipe.onCompleted: removeRequested()
}
```

A component has **properties** for what goes in and **signals** for what comes out. This one doesn't know about the list
it's in: it asks to be toggled or removed, and whoever uses it decides what that means.

Use it in `Main.qml`:

<!-- change Main.qml: replace block "delegate: CheckDelegate {" -->
```qml
        delegate: TaskRow {
            required property var modelData
            required property int index
            width: ListView.view.width
            task: modelData.text
            done: modelData.done
            onToggleRequested: window.toggle(index)
            onRemoveRequested: window.remove(index)
        }
```

Swipe a row to the left, with the mouse or a finger.

## 6. Nothing to do

An empty list looks broken. Say something instead, inside the `ListView`, below `model:`

<!-- change Main.qml: after "model: window.tasks" -->
```qml

        Label {
            anchors.centerIn: parent
            visible: list.count === 0
            text: "Nothing to do"
            opacity: 0.5
        }
```

And the number of open tasks in the title bar:

<!-- change Main.qml: replace "text: window.title" -->
```qml
            text: window.left > 0 ? window.title + " (" + window.left + ")" : window.title
```

## 7. Remember it

`Settings` keeps values when an app is closed. It comes from another module:

<!-- change Main.qml: after "import QtQuick.Layouts" -->
```qml
import QtCore
```

It takes simple values such as texts, so the tasks are written as one, in a format called JSON. Below the functions:

<!-- change Main.qml: after block "tasks = tasks.filter((task, i) => i !== index)" -->
```qml

    Settings {
        id: settings
        category: "tasks"
        property string saved
    }
    Component.onCompleted: if (settings.saved) tasks = JSON.parse(settings.saved)
    onTasksChanged: settings.saved = JSON.stringify(tasks)
```

Now add a task and choose *Preview › Start Again* (**☰** on Android). A new preview starts, and the task is there.

All previews share one place for their settings. The `category` keeps the ones of this app apart from others.

## The whole of Main.qml

<!-- final: Main.qml -->
```qml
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
```
<!-- picture: t3-end.png 390x600 | tasks = [{text: "Water the plants", done: false}, {text: "Learn QML", done: true}, {text: "Call Grace", done: false}, {text: "Return the library books", done: false}] -->

## Try it yourself

- Sort the done ones to the end, in `toggle`.
- Let new rows slide in: `ListView` has `add: Transition { … }`. It needs a `ListModel` to notice single rows, so
  this is a good moment to try one.
- Give tasks a date. The toolbox has a *Calendar* under *Input*.

**Next:** [a recipe book](4-recipe-book.md), about several pages, a theme, and wide screens.
