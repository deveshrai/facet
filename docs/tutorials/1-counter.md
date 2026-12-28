# Tutorial 1: a counter

*About 15 minutes. You need nothing but Facet, and no knowledge of QML.*

You'll make a page with a number that goes up and down, and on the way use the four things that make up most of the
work in Facet: a new page, the suggestions, the toolbox and the preview.

<!-- samples: 1 Counter -->

<img src="../pictures/t1-end.png" width="300" alt="The finished counter">

## 1. A blank page

1. Choose *New…* (in the *File* menu, or in **☰** on Android).
2. *Blank* is chosen already. Write `Hello` as the name and choose *Create*.

Facet makes a file `Hello.qml` in the folder you're in and shows it:

<!-- file: Hello.qml -->
```qml
import QtQuick

Rectangle {
    width: 390
    height: 844
    color: "white"
}
```

On a computer the preview opens beside it by itself: an empty white page. On Android press **Preview**.

What it says:

- `import QtQuick` makes the basic types known, such as `Rectangle` and `Text`.
- `Rectangle { … }` is an **object**. What is between the braces belongs to it.
- `width: 390` sets a **property**. Each has a name, a colon and a value.

Change `"white"` to `"#fff4e0"`. The page turns cream-colored as soon as the closing quotation mark is there.
You didn't save anything, and you don't have to for the preview. Then change it back.

## 2. Some text

Put the cursor at the end of the line `color: "white"` and press Return. Type `Te`.

A list opens below the cursor, with `Text` at the top. Press Return or tap it, and Facet writes the braces for you
and puts the cursor between them. Go on until it looks like this. `anch`, `cen` and `par` are enough for the list to
offer the rest.

<!-- change Hello.qml: after "color:" -->
```qml

    Text {
        anchors.centerIn: parent
        text: "Hello"
        color: "#1f6f8b"
        font.pixelSize: 96
        font.bold: true
    }
```

The `Text` is inside the `Rectangle`, so the rectangle is its **parent**, and `anchors.centerIn: parent` puts it in the
middle of that. Change the size of the preview with *Phone*, *Tablet* and *Window*: it stays in the middle.

> **While you type,** the page often makes no sense for a moment. The line at the bottom then turns red and says
> what's missing, and the preview goes on with the last version that did make sense.

## 3. A number of your own

A page can have properties that Qt doesn't know. Add two lines at the top of the `Rectangle`:

<!-- change Hello.qml: replace "Rectangle {" -->
```qml
Rectangle {
    id: page
    property int count: 0
```

`id: page` is a name for this object, so that others can refer to it. `property int count: 0` is a whole number
called `count` that begins at 0.

Now have the text show it:

<!-- change Hello.qml: replace "text: \"Hello\"" -->
```qml
        text: page.count
```

This is called a **binding**: the text isn't set to 0 once, it *is* `page.count`, whatever that becomes. Try it by
changing the `0` after `count:` to `12`, and back.

## 4. A button from the toolbox

1. Put the cursor on the line with the `}` that ends the `Text`, at its end.
2. Open the toolbox: *Components* beside the files, or **+** on a narrow screen.
3. In *Buttons*, click *Button*.

Two things happen. A new line appears at the top, because that is where buttons come from:

<!-- change Hello.qml: replace "import QtQuick" -->
```qml
import QtQuick
import QtQuick.Controls
```

And a button is written below the text. Change it to this:

<!-- change Hello.qml: after block "    Text {" -->
```qml
    Button {
        text: "+"
        onClicked: page.count += 1
    }
```

`onClicked` is a **handler**: what follows runs when the button is clicked.

Press the button in the preview a few times. Then change the color of the text and watch the number: it stays.
Facet starts your page again with each change, and gives it back what it had made of itself.

## 5. Below one another

The button is in the top left corner, because nothing says where it should go. A `Column` puts things below one
another. Place it around both, so that the whole file is this:

<!-- file: Hello.qml -->
```qml
import QtQuick
import QtQuick.Controls

Rectangle {
    id: page
    property int count: 0
    width: 390
    height: 844
    color: "white"

    Column {
        anchors.centerIn: parent
        spacing: 24

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: page.count
            color: "#1f6f8b"
            font.pixelSize: 96
            font.bold: true
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "+"
            onClicked: page.count += 1
        }
    }
}
```

To move lines further in, select them and press Tab. Shift+Tab moves them back out.

Note that it's now the column that is centered. Inside a `Column` an object may only say where it is from left to right;
from top to bottom is the column's business.

## 6. Two buttons

A `Row` is the same from left to right. Replace the button by a row of two:

<!-- change Hello.qml: replace block "Button {" -->
```qml
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12

            Button {
                text: "−"
                onClicked: page.count -= 1
            }
            Button {
                text: "+"
                onClicked: page.count += 1
            }
        }
```

## 7. A color that depends on it

A binding can be any calculation. Below zero the page is to turn red, and smoothly:

<!-- change Hello.qml: replace "color: \"white\"" -->
```qml
    color: count < 0 ? "#fdecea" : "white"
    Behavior on color { ColorAnimation { duration: 300 } }
```

`a ? b : c` means: if a, then b, otherwise c. `Behavior on color` says how every change of `color` goes: over 300
milliseconds. It's in the toolbox too, under *Animation*.

Press **−** until the number is below zero.

## 8. Save it

Until now the file on the disk is the blank one. The **•** in the tab says so. Save it with *File › Save*
(Command+S on a Mac, Ctrl+S elsewhere).

## The whole page

<!-- final: Hello.qml -->
```qml
import QtQuick
import QtQuick.Controls

Rectangle {
    id: page
    property int count: 0
    width: 390
    height: 844
    color: count < 0 ? "#fdecea" : "white"
    Behavior on color { ColorAnimation { duration: 300 } }

    Column {
        anchors.centerIn: parent
        spacing: 24

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: page.count
            color: "#1f6f8b"
            font.pixelSize: 96
            font.bold: true
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12

            Button {
                text: "−"
                onClicked: page.count -= 1
            }
            Button {
                text: "+"
                onClicked: page.count += 1
            }
        }
    }
}
```

<!-- picture: t1-end.png 390x600 Hello.qml | count = 3 -->

## Try it yourself

- A third button, *Reset*, that sets the count to 0. Let it be there only when there is something to reset:
  `visible: page.count !== 0`.
- Let the number jump a little when it changes. The toolbox has *SpringAnimation*.
- Hold a button to count quickly: `autoRepeat: true`.

**Next:** [a profile card](2-profile-card.md), about layouts, components of your own, and light and dark.
