# Tutorial 2: a profile card

*About 25 minutes. After [tutorial 1](1-counter.md).*

A card with a picture, a name, some numbers and a button, that looks right on a phone and on a tablet, in light and in
dark. You'll use layouts, make two components of your own, and let things move.

<!-- samples: 2 Profile card -->

<img src="../pictures/t2-light.png" width="300" alt="The card in light"> <img src="../pictures/t2-dark.png" width="300" alt="The card in dark">

## 1. A folder for it

Several files belong to this one, so give it a folder of its own. Make an empty folder with your file manager,
called `Profile`. Facet's *Open Folder…* says that there are no QML files in it, which is true, and *New…*
now writes into it. Make a *Blank* page called `Main`. (Facet begins with `Main.qml` when it opens a folder.)

Replace what's in there by this:

<!-- file: Main.qml -->
```qml
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: page
    width: 390
    height: 844
    Material.theme: Material.System
    Material.accent: "#1f8fb3"
    color: Material.backgroundColor
}
```

**What's new:** `QtQuick.Controls.Material` is the buttons, fields and so on in the look of Android. With plain
`QtQuick.Controls` they look like the system the preview runs on, on a Mac like the Mac's. For a page that is to look the
same everywhere, name the style.

`Material.theme: Material.System` goes along with light and dark. Press *Auto* in Facet's toolbar: it turns to
*Light*, then to *Dark*, and the page changes with it.

## 2. The card

Below `color:`, add a rectangle with round corners:

<!-- change Main.qml: after "color: Material.backgroundColor" -->
```qml

    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 420)
        height: content.implicitHeight + 48
        radius: 24
        color: page.Material.theme === Material.Dark ? "#2a3138" : "#f2f6f8"

        ColumnLayout {
            id: content
            anchors.fill: parent
            anchors.margins: 24
            spacing: 12

            Label {
                text: "Ada Lovelace"
                font.pixelSize: 26
                font.bold: true
                Layout.alignment: Qt.AlignHCenter
            }
            Label {
                text: "Mathematician. Wrote the first program, for a machine that was never built."
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                opacity: 0.7
                Layout.fillWidth: true
            }
        }
    }
```

- `Math.min(parent.width - 32, 420)`: as wide as the page with a margin, but never more than 420. Try *Tablet*.
- `height: content.implicitHeight + 48`: as high as what's in it wants to be, plus the margins.
- `ColumnLayout` is a `Column` that can also stretch things. What it should do with an object is written in that
  object, as `Layout.…`. Type `Layout.` and the list shows what there is.

## 3. A component of your own

The card gets a round picture. That's a thing one might need more often, so it gets a file: *New…*, *Blank*, name
`Avatar`.

<!-- file: Avatar.qml -->
```qml
import QtQuick

Rectangle {
    id: avatar
    property string name: "Ada Lovelace"
    readonly property string initials: name.split(" ").map(word => word.charAt(0)).join("")

    width: 96
    height: width
    radius: width / 2
    gradient: Gradient {
        GradientStop { position: 0; color: "#35b6d6" }
        GradientStop { position: 1; color: "#7a6be0" }
    }

    Text {
        anchors.centerIn: parent
        text: avatar.initials
        color: "white"
        font.pixelSize: avatar.width * 0.38
        font.bold: true
    }
}
```

The preview shows the avatar by itself, because Facet previews a new file at once. Good for working on a component.

A file whose name begins with a capital letter is a type, called like the file. Go back to `Main.qml` with its tab
and type `Av` below the `spacing: 12` of the layout. *Avatar* is in the list, *in this folder*:

<!-- change Main.qml: after "spacing: 12" -->
```qml

            Avatar {
                name: "Ada Lovelace"
                Layout.alignment: Qt.AlignHCenter
            }
```

Press **Preview** to show `Main.qml` again. From now on you can edit either file, and the preview shows the page with both.

Try it: go to `Avatar.qml` and change `width: 96` to `120`.

## 4. Another one, with numbers

A second component, `Figure.qml`, for a number with a word below it:

<!-- file: Figure.qml -->
```qml
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

ColumnLayout {
    id: figure
    property int value: 0
    property string label: "things"
    spacing: 0
    Layout.fillWidth: true

    Label {
        text: figure.value.toLocaleString(Qt.locale("en_US"), "f", 0)
        font.pixelSize: 22
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        Layout.fillWidth: true
    }
    Label {
        text: figure.label
        font.pixelSize: 12
        opacity: 0.6
        horizontalAlignment: Text.AlignHCenter
        Layout.fillWidth: true
    }
}
```

The card will show three of them. One is going to change, so the page gets a property for it, at the top. The second one
is for later:

<!-- change Main.qml: after "id: page" -->
```qml
    property int followers: 12840
    property bool following: false
```

Now the three, below the text about Ada:

<!-- change Main.qml: after block "opacity: 0.7" -->
```qml
            RowLayout {
                uniformCellSizes: true
                Layout.fillWidth: true
                Layout.topMargin: 8
                Layout.bottomMargin: 8
                Figure { value: 1843; label: "Year" }
                Figure { value: 7; label: "Notes" }
                Figure { value: page.followers; label: "Followers" }
            }
```

`uniformCellSizes` gives each of the three the same width.

> **A mistake that shows anyway.** Write `page.folowers`, and the card is still there, with a 0. The name is looked up only when
> the page runs, so the status line doesn't turn red, but yellow, and says *Unable to assign [undefined] to int*.
> [Messages from your page](../MANUAL.md#messages-from-your-page) has more about these.

## 5. A button that does something

Below the row of figures:

<!-- change Main.qml: after block "label: \"Followers\"" -->
```qml
            Button {
                text: page.following ? "Following" : "Follow"
                highlighted: !page.following
                Layout.fillWidth: true
                onClicked: {
                    page.following = !page.following
                    page.followers += page.following ? 1 : -1
                }
            }
```

Press it: the word, the look of the button and the number change. Nobody has to tell the label about the new number,
because all of them are bindings.

## 6. A shadow and some life

The toolbox has a *Shadow* in its group *Shapes and pictures*: a whole example with a box of its own. Here only the shadow is
needed, so write it by hand. It comes from another module:

<!-- change Main.qml: after "import QtQuick.Layouts" -->
```qml
import QtQuick.Effects
```

The shadow has to be *before* the card in the file, because what comes later is drawn above:

<!-- change Main.qml: before "    Rectangle {" -->
```qml
    RectangularShadow {
        anchors.fill: card
        radius: card.radius
        offset.y: 6
        blur: 28
        color: "#40000000"
        scale: card.scale
    }
```

Last, the card comes up a little when it's touched. Inside the card, below its `color:` line:

<!-- change Main.qml: after "color: page.Material" -->
```qml
        scale: hover.hovered || tap.pressed ? 1.03 : 1
        Behavior on scale { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

        HoverHandler { id: hover }
        TapHandler { id: tap }
```

`HoverHandler` knows whether the mouse is over the card, `TapHandler` whether a finger or a button is down.

## The whole of Main.qml

<!-- final: Main.qml -->
```qml
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Effects

Rectangle {
    id: page
    property int followers: 12840
    property bool following: false
    width: 390
    height: 844
    Material.theme: Material.System
    Material.accent: "#1f8fb3"
    color: Material.backgroundColor

    RectangularShadow {
        anchors.fill: card
        radius: card.radius
        offset.y: 6
        blur: 28
        color: "#40000000"
        scale: card.scale
    }
    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 420)
        height: content.implicitHeight + 48
        radius: 24
        color: page.Material.theme === Material.Dark ? "#2a3138" : "#f2f6f8"
        scale: hover.hovered || tap.pressed ? 1.03 : 1
        Behavior on scale { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

        HoverHandler { id: hover }
        TapHandler { id: tap }

        ColumnLayout {
            id: content
            anchors.fill: parent
            anchors.margins: 24
            spacing: 12

            Avatar {
                name: "Ada Lovelace"
                Layout.alignment: Qt.AlignHCenter
            }

            Label {
                text: "Ada Lovelace"
                font.pixelSize: 26
                font.bold: true
                Layout.alignment: Qt.AlignHCenter
            }
            Label {
                text: "Mathematician. Wrote the first program, for a machine that was never built."
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                opacity: 0.7
                Layout.fillWidth: true
            }
            RowLayout {
                uniformCellSizes: true
                Layout.fillWidth: true
                Layout.topMargin: 8
                Layout.bottomMargin: 8
                Figure { value: 1843; label: "Year" }
                Figure { value: 7; label: "Notes" }
                Figure { value: page.followers; label: "Followers" }
            }
            Button {
                text: page.following ? "Following" : "Follow"
                highlighted: !page.following
                Layout.fillWidth: true
                onClicked: {
                    page.following = !page.following
                    page.followers += page.following ? 1 : -1
                }
            }
        }
    }
}
```
<!-- picture: t2-light.png 390x620 -->
<!-- picture: t2-dark.png 390x620 dark | following = true; followers = 12841 -->

## Try it yourself

- Give the avatar a real picture: put a file `ada.jpg` into the folder and an `Image` into `Avatar.qml`, with
  `source: "ada.jpg"`. To make it round, look at *MultiEffect* and its `maskEnabled`.
- Show two cards side by side on a tablet. Make the card a component `ProfileCard.qml` first.
- Let the number count up when it changes: `Behavior on value` in `Figure.qml`.

**Next:** [a task list](3-task-list.md), about lists, input, and keeping data.
