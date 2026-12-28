# Tutorial 4: a recipe book

*About 35 minutes. After [tutorial 3](3-task-list.md).*

Most apps have a list, and a page for what's chosen in it. On a phone one page covers the other; on a tablet there is room
for both. Here is an app that does both, with its colors in one place and its data in another.

<!-- samples: 4 Recipe book -->

<img src="../pictures/t4-list.png" width="240" alt="The list on a phone"> <img src="../pictures/t4-page.png" width="240" alt="A recipe on a phone">

<img src="../pictures/t4-wide.png" width="640" alt="Both on a tablet">

## 1. Colors in one place

Make a folder `Recipes`, open it, and in it a file `Look.qml`:

<!-- file: Look.qml -->
```qml
pragma Singleton
import QtQuick

QtObject {
    readonly property bool dark: Application.styleHints.colorScheme === Qt.ColorScheme.Dark
    readonly property color page: dark ? "#171310" : "#fbf6ee"
    readonly property color card: dark ? "#2a231d" : "#ffffff"
    readonly property color text: dark ? "#f3e9dc" : "#3a2c20"
    readonly property color faint: dark ? "#a99a89" : "#8b7a69"
    readonly property color accent: "#c8553d"
    readonly property int margin: 16
}
```

`pragma Singleton` in the first line means that there is exactly one of it. Every file can use it by its name:
`Look.accent`. If you want another accent color, you change it here, and the whole app follows.

In a Qt project a singleton has to be declared in CMake as well ([tutorial 7](7-into-an-app.md)). In Facet the first line
is enough.

The preview of this file is empty, for there's nothing in it to see.

## 2. The recipes

The data gets a file, too. It's a singleton again, `Recipes.qml`:

<!-- file: Recipes.qml -->
```qml
pragma Singleton
import QtQuick

QtObject {
    readonly property var all: [
        {
            name: "Tomato soup", sign: "🍅", minutes: 30,
            needs: ["1 kg tomatoes", "1 onion", "2 cloves of garlic", "Basil"],
            steps: ["Chop everything.", "Fry the onion and the garlic.", "Add the tomatoes and let it simmer for 20 minutes.", "Blend it and add the basil."]
        },
        {
            name: "Pancakes", sign: "🥞", minutes: 20,
            needs: ["200 g flour", "2 eggs", "300 ml milk", "A pinch of salt"],
            steps: ["Whisk it all into a batter.", "Let it rest for 10 minutes.", "Bake thin pancakes in a hot pan."]
        },
        {
            name: "Lemon cake", sign: "🍋", minutes: 70,
            needs: ["250 g butter", "250 g sugar", "4 eggs", "250 g flour", "2 lemons"],
            steps: ["Beat the butter and the sugar.", "Add the eggs one by one, then the flour and the peel of the lemons.", "Bake for 50 minutes at 170 °C.", "Pour the juice over the warm cake."]
        }
    ]
}
```

## 3. The list

`RecipeList.qml` shows them and says which one was chosen:

<!-- file: RecipeList.qml -->
```qml
import QtQuick
import QtQuick.Controls.Basic

ListView {
    id: list
    property int chosen: -1
    signal opened(int index)

    model: Recipes.all
    spacing: 10
    topMargin: Look.margin
    bottomMargin: Look.margin

    delegate: ItemDelegate {
        id: row
        required property var modelData
        required property int index
        width: ListView.view.width
        height: 76
        leftInset: Look.margin
        rightInset: Look.margin
        leftPadding: 2 * Look.margin
        onClicked: list.opened(index)

        background: Rectangle {
            radius: 14
            color: Look.card
            border.width: 2
            border.color: row.index === list.chosen ? Look.accent : "transparent"
            opacity: row.down ? 0.7 : 1
        }
        contentItem: Row {
            spacing: 14
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: row.modelData.sign
                font.pixelSize: 34
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                Text { text: row.modelData.name; color: Look.text; font.pixelSize: 17; font.bold: true }
                Text { text: row.modelData.minutes + " minutes"; color: Look.faint; font.pixelSize: 13 }
            }
        }
    }
}
```

The preview shows it by itself. Its background is white because nobody has given it one. That will be the page's
business.

This one uses `QtQuick.Controls.Basic`, a plain style that lets you draw all of a control yourself. `background` and
`contentItem` are the parts most controls are made of. An *inset* keeps the background away from the edge, a *padding* the
content. The row itself is as wide as the list, so a finger can't miss it.

## 4. A recipe

`RecipePage.qml`:

<!-- file: RecipePage.qml -->
```qml
import QtQuick
import QtQuick.Controls.Basic

Flickable {
    id: page
    property var recipe: Recipes.all[0]
    contentHeight: content.height + 2 * Look.margin
    clip: true
    ScrollBar.vertical: ScrollBar {}

    Column {
        id: content
        x: Look.margin
        y: Look.margin
        width: Math.min(page.width - 2 * Look.margin, 600)
        spacing: 10

        Text { text: page.recipe.sign; font.pixelSize: 72 }
        Text { width: parent.width; text: page.recipe.name; color: Look.text; font.pixelSize: 30; font.bold: true; wrapMode: Text.Wrap }
        Text { text: page.recipe.minutes + " minutes"; color: Look.accent; font.pixelSize: 15 }

        Text { topPadding: 14; text: "You need"; color: Look.text; font.pixelSize: 18; font.bold: true }
        Repeater {
            model: page.recipe.needs
            CheckBox {
                id: need
                required property string modelData
                text: modelData
                palette { windowText: Look.text; text: Look.accent; base: Look.card; mid: Look.faint }
                opacity: checked ? 0.5 : 1
            }
        }

        Text { topPadding: 14; text: "How it's done"; color: Look.text; font.pixelSize: 18; font.bold: true }
        Repeater {
            model: page.recipe.steps
            Text {
                required property string modelData
                required property int index
                width: content.width
                text: (index + 1) + ".  " + modelData
                color: Look.text
                font.pixelSize: 16
                lineHeight: 1.3
                wrapMode: Text.Wrap
            }
        }
    }
}
```

The page has a recipe from the start, `Recipes.all[0]`, although the app will always give it one. That way the page can be
previewed by itself. It's worth doing in every page you make.

A `palette` has the colors a control is drawn with. Here they come from `Look`, so that the check boxes fit in the dark as well.

## 5. The window, for a phone

Now `Main.qml`, with a `StackView`: pages lie on each other, `push` puts one on top and `pop` takes it off.

<!-- file: Main.qml -->
```qml
import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: "Recipes"
    color: Look.page

    property int chosen: -1

    header: ToolBar {
        contentHeight: 56
        background: Rectangle { color: Look.accent }

        ToolButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: stack.depth > 1
            text: "‹"
            font.pixelSize: 28
            palette.buttonText: "white"
            background: null
            onClicked: stack.pop()
        }
        Text {
            anchors.centerIn: parent
            text: window.title
            color: "white"
            font.pixelSize: 19
            font.bold: true
        }
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: list
    }

    Component {
        id: list
        RecipeList {
            onOpened: index => {
                window.chosen = index
                stack.push(recipe)
            }
        }
    }
    Component {
        id: recipe
        RecipePage { recipe: Recipes.all[window.chosen] }
    }
}
```
<!-- picture: t4-list.png 390x640 -->
<!-- picture: t4-page.png 390x640 | chosen = 1; stack.push(recipe) -->

A `Component` is a pattern: nothing is made of it until someone asks, here the `StackView`.

The header is a `ToolBar`, not a plain `Rectangle`, because it leaves room for the system's own bar at the top of a phone. Its color goes on behind that bar.

Choose a recipe in the preview. Now go to `RecipePage.qml` and change `font.pixelSize: 72` to `96`. The recipe stays
open. While there are pages on a stack, Facet changes the running app in place instead of starting it again, so you can
work on a page deep in an app without walking there each time.

## 6. And for a tablet

When there is room, list and recipe go side by side. The app has to know when that is. Below `property int chosen`:

<!-- change Main.qml: after "property int chosen: -1" -->
```qml
    readonly property bool wide: width >= 700
```

The two sides go below the `StackView`:

<!-- change Main.qml: after block "    StackView {" -->
```qml
    Row {
        anchors.fill: parent
        visible: window.wide

        RecipeList {
            width: 300
            height: parent.height
            chosen: Math.max(0, window.chosen)
            onOpened: index => window.chosen = index
        }
        RecipePage {
            width: parent.width - 300
            height: parent.height
            recipe: Recipes.all[Math.max(0, window.chosen)]
        }
    }
```

And the stack is only there on a phone:

<!-- change Main.qml: replace "initialItem: list" -->
```qml
        visible: !window.wide
        initialItem: list
```

The way back is only needed with the stack, too:

<!-- change Main.qml: replace "visible: stack.depth > 1" -->
```qml
            visible: !window.wide && stack.depth > 1
```

Press *Tablet*, then *Phone*. Then *Window*, and pull at the corner of the preview: at 700 it changes from one to the
other.

> **Not "is it a tablet?", but "is there room?"** Windows on tablets, foldables and desktops can have any size, and may
> change it while the app runs. A width that decides is right for all of them.

## 7. The Back button

On Android, Back would close the app even with a recipe open. The window is told first, and can say no. Below the line with
`wide`:

<!-- change Main.qml: after "readonly property bool wide" -->
```qml

    onClosing: close => {
        if (!wide && stack.depth > 1) {
            close.accepted = false
            stack.pop()
        }
    }
```

You can try it on a computer: close the preview's window while a recipe is open.

## The whole of Main.qml

<!-- final: Main.qml -->
```qml
import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: "Recipes"
    color: Look.page

    property int chosen: -1
    readonly property bool wide: width >= 700

    onClosing: close => {
        if (!wide && stack.depth > 1) {
            close.accepted = false
            stack.pop()
        }
    }

    header: ToolBar {
        contentHeight: 56
        background: Rectangle { color: Look.accent }

        ToolButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: !window.wide && stack.depth > 1
            text: "‹"
            font.pixelSize: 28
            palette.buttonText: "white"
            background: null
            onClicked: stack.pop()
        }
        Text {
            anchors.centerIn: parent
            text: window.title
            color: "white"
            font.pixelSize: 19
            font.bold: true
        }
    }

    StackView {
        id: stack
        anchors.fill: parent
        visible: !window.wide
        initialItem: list
    }
    Row {
        anchors.fill: parent
        visible: window.wide

        RecipeList {
            width: 300
            height: parent.height
            chosen: Math.max(0, window.chosen)
            onOpened: index => window.chosen = index
        }
        RecipePage {
            width: parent.width - 300
            height: parent.height
            recipe: Recipes.all[Math.max(0, window.chosen)]
        }
    }

    Component {
        id: list
        RecipeList {
            onOpened: index => {
                window.chosen = index
                stack.push(recipe)
            }
        }
    }
    Component {
        id: recipe
        RecipePage { recipe: Recipes.all[window.chosen] }
    }
}
```
<!-- picture: t4-wide.png 1000x620 dark | chosen = 2 -->

## Try it yourself

- A search field above the list. *List and details* among the starter pages shows one.
- When the window gets wide with a recipe open, and narrow again, the recipe should still be open. What has to
  happen in `onWideChanged`?
- Another transition for the pages: `StackView` has `pushEnter` and `pushExit`.

**Next:** [the weather](5-weather.md), about data from the web.
