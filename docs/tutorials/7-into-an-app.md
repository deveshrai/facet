# Tutorial 7: into a real app

*About 30 minutes. You need [Quarry](https://github.com/deveshrai/quarry) on Android, or Qt 6.8 or newer with Qt Creator on a
computer. After [tutorial 3](3-task-list.md).*

Facet shows interfaces. It doesn't make programs that can be installed. For that the same QML files go into a Qt project,
and this tutorial makes one of the task list, with a part in C++.

<!-- samples: 7 Tasks app -->

## 1. The project

**The short way:** *File › Export as Qt Project…* in Facet writes all of this part for you. See
[the manual](../MANUAL.md#exporting-a-qt-project). It's still good to know what is in there, so here it is by hand.

A Qt app needs three things: the QML files, a small `main.cpp` that starts them, and a `CMakeLists.txt` that says what
belongs together. Lay them out like this:

    TasksApp/
    ├── CMakeLists.txt
    ├── main.cpp
    └── qml/
        ├── Main.qml       from tutorial 3
        └── TaskRow.qml

The QML files have a folder of their own. That's the one to open in Facet.

Facet doesn't make a `CMakeLists.txt` or a `main.cpp` by hand. Make the two in Quarry or Qt Creator, or with any text editor.
Quarry and Qt Creator can also begin with a finished project: *New Project › Application › Qt Quick Application*.

`CMakeLists.txt`:

<!-- text: CMakeLists.txt -->
```cmake
cmake_minimum_required(VERSION 3.21)
project(TasksApp VERSION 1.0 LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appTasks main.cpp)

qt_add_qml_module(appTasks
    URI TasksApp
    QML_FILES
        qml/Main.qml
        qml/TaskRow.qml
)
target_link_libraries(appTasks PRIVATE Qt6::Quick Qt6::QuickControls2)
```

`main.cpp`:

<!-- text: main.cpp -->
```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Example"); // Settings needs both names
    QCoreApplication::setApplicationName("Tasks");

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("TasksApp", "Main");
    return app.exec();
}
```

Open `CMakeLists.txt` in Quarry or Qt Creator, and press the green arrow. It's the app from the preview, now as a program.

The program is called `appTasks` and not `TasksApp`, because CMake makes a folder with the name of the module, and on Macs
and on Windows the two can't be in the same place, not even with other capitals.

**Each new QML file has to be added to `QML_FILES`.** Facet doesn't need that and doesn't do it. If a component you made in
Facet is "not a type" in the app, this is nearly always the reason.

**Singletons** need one line more, for each of them, *before* `qt_add_qml_module`:

```cmake
set_source_files_properties(qml/Look.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
```

## 2. Both at the same time

From now on there are two ways to see a change:

| | Facet | Building |
|---|---|---|
| A color, a margin, a new row | shows as you type | takes a build, and begins at the start |
| C++ | on a Mac, a moment after you type | can |
| Icons, permissions, installing | can't | can |

So the work goes back and forth: design in Facet, save, build now and then. Quarry and Qt Creator notice when a file was
changed by another program and load it again, and so does Facet.

On Android, the project has to be in a folder that both apps may open, such as `Documents`. Quarry can also keep projects in
its own storage, and Facet can't look into that.

## 3. A part in C++

Say the tasks are to be kept by a class in C++, `TaskStore`, because later they'll come from a database. Then the QML would
say `TaskStore { … }`. On a Mac, Facet can build that and show it. [Tutorial 8](8-with-cpp.md) is about how. On Android it has only a stand-in, with no tasks in it.

There's a way to see the page with any tasks you like, everywhere, and it makes for tidier apps anyway: **the page doesn't know where its data comes from.** Split
`Main.qml` in two. `TasksPage.qml` is all that one can see. It's given the tasks and says what is wanted:

<!-- folder -->
<!-- file: qml/TaskRow.qml -->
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
<!-- file: qml/TasksPage.qml -->
```qml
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
```

`Preview.qml` shows it with made-up data. It's only for Facet, and isn't in `QML_FILES`:

<!-- file: qml/Preview.qml -->
```qml
import QtQuick

TasksPage {
    width: 390
    height: 844
    tasks: [
        { text: "Water the plants", done: false },
        { text: "A task with a name that is far too long for one line on a phone", done: false },
        { text: "Learn QML", done: true }
    ]
}
```
<!-- picture: t7-preview.png 390x560 qml/Preview.qml -->

<img src="../pictures/t7-preview.png" width="300" alt="The page with made-up data">

And `Main.qml` puts the page and the C++ class together. To show this one, open the project's folder in Facet, not only `qml`:

<!-- text: qml/Main.qml -->
```js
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
```

The class, `taskstore.h`:

<!-- text: taskstore.h -->
```cpp
#pragma once

#include <QObject>
#include <QVariant>
#include <qqmlintegration.h>

class TaskStore : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList tasks READ tasks NOTIFY tasksChanged)
public:
    QVariantList tasks() const { return m_tasks; }

    Q_INVOKABLE void add(const QString &text)
    {
        if (text.trimmed().isEmpty())
            return;
        m_tasks << QVariantMap{{"text", text.trimmed()}, {"done", false}};
        emit tasksChanged();
    }
    Q_INVOKABLE void toggle(int index)
    {
        if (index < 0 || index >= m_tasks.size())
            return;
        QVariantMap task = m_tasks[index].toMap();
        task["done"] = !task["done"].toBool();
        m_tasks[index] = task;
        emit tasksChanged();
    }
    Q_INVOKABLE void remove(int index)
    {
        if (index < 0 || index >= m_tasks.size())
            return;
        m_tasks.removeAt(index);
        emit tasksChanged();
    }

signals:
    void tasksChanged();

private:
    QVariantList m_tasks;
};
```

And `CMakeLists.txt` gets the new files:

<!-- text: CMakeLists.txt -->
```cmake
cmake_minimum_required(VERSION 3.21)
project(TasksApp VERSION 1.0 LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appTasks main.cpp)

qt_add_qml_module(appTasks
    URI TasksApp
    SOURCES taskstore.h
    QML_FILES
        qml/Main.qml
        qml/TaskRow.qml
        qml/TasksPage.qml
)
target_include_directories(appTasks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(appTasks PRIVATE Qt6::Quick Qt6::QuickControls2)
```

All of it is in [samples/7 Tasks app](https://github.com/deveshrai/facet/tree/main/samples/7%20Tasks%20app).

`QML_ELEMENT` makes the class a type in QML, and `emit tasksChanged()` tells the bindings to look again.

## 4. What this gives you

- **Every page can be designed** without the rest of the app, with the data that's hard to get otherwise: no tasks, a
  thousand, a very long one.
- **The C++ can change** without a page noticing.
- Each page can be tested by itself.

Make a second file like `Preview.qml` for the empty list. Previews are cheap.

## Try it yourself

- Let `TaskStore` keep the tasks, with `QSettings`.
- Give the app an icon. In Quarry that's *Build › App Settings…*
- Show the app on another device. In Quarry that's *Build › Devices…*

**Back to** [the manual](../MANUAL.md) · [all tutorials](README.md)
