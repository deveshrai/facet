<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Placing things

Three ways to say where things go. **Anchors** tie edges together, see [`Item`](items.md#item). **Positioners** (`Column`, `Row`, `Grid`, `Flow`) put things beside one another and leave their size alone. **Layouts** (`ColumnLayout`, `RowLayout`, `GridLayout`) also stretch them.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[Column](#column) · [Row](#row) · [Grid](#grid) · [Flow](#flow) · [Positioner](#positioner) · [ColumnLayout](#columnlayout) · [RowLayout](#rowlayout) · [GridLayout](#gridlayout) · [StackLayout](#stacklayout) · [FlexboxLayout](#flexboxlayout) · [Layout](#layout) · [LayoutItemProxy](#layoutitemproxy) · [SplitView](#splitview) · [SplitHandle](#splithandle) · [Flickable](#flickable) · [ScrollView](#scrollview) · [ScrollBar](#scrollbar) · [ScrollIndicator](#scrollindicator)

## Column

Puts things below one another, each at its own size.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-column.html)

| Name | Kind | What it is |
|---|---|---|
| `spacing` | real | The room between two. |
| `padding` | real | The room around all of them. `topPadding` and so on for one side. |
| `add` | Transition | How a new one appears, a `Transition`. |
| `move` | Transition | How the others make room, a `Transition`. |
| `populate` | Transition | How the first ones appear. |
| `onPositioningComplete` | signal | Everything has its place. |
| `forceLayout()` | function | Places them now instead of a moment later. |

*Also there:* `bottomPadding`, `leftPadding`, `rightPadding`, `topPadding`.

```qml
Column {
    spacing: 8

    Rectangle { width: 120; height: 40; color: "#4fb8d8" }
    Rectangle { width: 120; height: 40; color: "#9ad29a" }
}
```

## Row

Puts things beside one another, each at its own size.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-row.html)

| Name | Kind | What it is |
|---|---|---|
| `layoutDirection` | choice | From left to right, or from right to left. One of `Qt.LeftToRight`, `Qt.RightToLeft`, `Qt.LayoutDirectionAuto`. |

*Also there:* `add`, `bottomPadding`, `leftPadding`, `move`, `padding`, `populate`, `rightPadding`, `spacing`, `topPadding`, `onPositioningComplete`, `forceLayout()`.

```qml
Row {
    spacing: 8

    Rectangle { width: 40; height: 40; color: "#4fb8d8" }
    Rectangle { width: 40; height: 40; color: "#9ad29a" }
}
```

## Grid

Puts things in rows and columns, each at its own size.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-grid.html)

| Name | Kind | What it is |
|---|---|---|
| `columns` | int | How many beside one another. 4, if you don't say. |
| `rows` | int | How many below one another. |
| `columnSpacing` | real | The room between columns. |
| `rowSpacing` | real | The room between rows. |
| `flow` | choice | Whether it fills the rows first, or the columns. One of `Grid.LeftToRight`, `Grid.TopToBottom`. |
| `horizontalItemAlignment` | choice | Where a thing is in a cell that's too wide. One of `Grid.AlignLeft`, `Grid.AlignRight`, `Grid.AlignHCenter`. |
| `verticalItemAlignment` | choice | Where a thing is in a cell that's too high. One of `Grid.AlignTop`, `Grid.AlignBottom`, `Grid.AlignVCenter`. |
| `layoutDirection` | choice | From left to right, or from right to left. One of `Qt.LeftToRight`, `Qt.RightToLeft`, `Qt.LayoutDirectionAuto`. |

*Also there:* `add`, `bottomPadding`, `leftPadding`, `move`, `padding`, `populate`, `rightPadding`, `spacing`, `topPadding`, `onPositioningComplete`, `forceLayout()`.

```qml
Grid {
    columns: 3
    spacing: 8

    Repeater {
        model: 9
        Rectangle { width: 40; height: 40; radius: 6; color: "#4fb8d8" }
    }
}
```

## Flow

Puts things beside one another, and goes on in the next line when the width is used up. Like words in a text.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-flow.html)

| Name | Kind | What it is |
|---|---|---|
| `flow` | choice | From left to right, or from top to bottom. One of `Flow.LeftToRight`, `Flow.TopToBottom`. |
| `layoutDirection` | choice | From left to right, or from right to left. One of `Qt.LeftToRight`, `Qt.RightToLeft`, `Qt.LayoutDirectionAuto`. |

*Also there:* `add`, `bottomPadding`, `leftPadding`, `move`, `padding`, `populate`, `rightPadding`, `spacing`, `topPadding`, `onPositioningComplete`, `forceLayout()`.

```qml
Flow {
    width: parent.width
    spacing: 8

    Repeater {
        model: 12
        Rectangle { width: 70; height: 32; radius: 16; color: "#4fb8d8" }
    }
}
```

## Positioner

Tells an item in one of the four where it is among the others.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-positioner.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `Positioner.index` | int, read-only | Its number, from 0. |
| `Positioner.isFirstItem` | bool, read-only | Whether it's the first. |
| `Positioner.isLastItem` | bool, read-only | Whether it's the last. |

## ColumnLayout

Puts things below one another and shares the room among them. How, each of them says itself with [`Layout`](#layout).

`import QtQuick.Layouts` · has all that [`Layout`](#layout) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-layouts-columnlayout.html)

| Name | Kind | What it is |
|---|---|---|
| `spacing` | real | The room between two. |
| `uniformCellSizes` | bool | Whether all get the same height. |
| `layoutDirection` | choice | From left to right, or from right to left. One of `Qt.LeftToRight`, `Qt.RightToLeft`, `Qt.LayoutDirectionAuto`. |

```qml
ColumnLayout {
    anchors.fill: parent
    anchors.margins: 16
    spacing: 12

    Label { text: "First" }
    Button {
        text: "As wide as there is room"
        Layout.fillWidth: true
    }
}
```

## RowLayout

Puts things beside one another and shares the room among them.

`import QtQuick.Layouts` · has all that [`Layout`](#layout) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-layouts-rowlayout.html)

| Name | Kind | What it is |
|---|---|---|
| `spacing` | real | The room between two. |
| `uniformCellSizes` | bool | Whether all get the same height. |
| `layoutDirection` | choice | From left to right, or from right to left. One of `Qt.LeftToRight`, `Qt.RightToLeft`, `Qt.LayoutDirectionAuto`. |

```qml
RowLayout {
    width: parent.width
    spacing: 12

    Label {
        text: "Left"
        Layout.fillWidth: true
    }
    Button { text: "Right" }
}
```

## GridLayout

Rows and columns that share the room.

`import QtQuick.Layouts` · has all that [`Layout`](#layout) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-layouts-gridlayout.html)

| Name | Kind | What it is |
|---|---|---|
| `columns` | int | How many beside one another. |
| `rows` | int | How many below one another, if it's filled by columns. |
| `columnSpacing` | real | The room between columns. |
| `rowSpacing` | real | The room between rows. |
| `flow` | choice | Whether it fills the rows first, or the columns. One of `GridLayout.LeftToRight`, `GridLayout.TopToBottom`. |
| `uniformCellWidths` | bool | Whether all columns are equally wide. |
| `uniformCellHeights` | bool | Whether all rows are equally high. |
| `layoutDirection` | choice | From left to right, or from right to left. One of `Qt.LeftToRight`, `Qt.RightToLeft`, `Qt.LayoutDirectionAuto`. |

```qml
GridLayout {
    width: parent.width
    columns: 2
    columnSpacing: 12
    rowSpacing: 12

    Label { text: "Name" }
    TextField { Layout.fillWidth: true }
    Label { text: "City" }
    TextField { Layout.fillWidth: true }
}
```

## StackLayout

Things on top of each other, of which one shows. For pages with tabs.

`import QtQuick.Layouts` · has all that [`Layout`](#layout) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-layouts-stacklayout.html)

| Name | Kind | What it is |
|---|---|---|
| `currentIndex` | int | Which one. |
| `count` | int, read-only | How many there are. |
| `itemAt(index)` | function | The one with a number. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `StackLayout.index` | int, read-only | Its number, for the pages in it. |
| `StackLayout.isCurrentItem` | bool, read-only | Whether it's the one that shows. |

*Also there:* `StackLayout.layout`.

```qml
StackLayout {
    id: pages
    anchors.fill: parent
    currentIndex: 0

    Label { text: "Page 0" }
    Label { text: "Page 1" }
}
```

## FlexboxLayout

Like flexbox in web pages.

`import QtQuick.Layouts` · has all that [`Layout`](#layout) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-layouts-flexboxlayout.html)

| Name | Kind | What it is |
|---|---|---|
| `direction` | choice | Which way it goes. One of `FlexboxLayout.Column`, `FlexboxLayout.ColumnReverse`, `FlexboxLayout.Row`, `FlexboxLayout.RowReverse`. |
| `wrap` | choice | Whether it goes on in another line. One of `FlexboxLayout.NoWrap`, `FlexboxLayout.Wrap`, `FlexboxLayout.WrapReverse`. |
| `justifyContent` | choice | How the room is shared along the way. One of `FlexboxLayout.JustifyStart`, `FlexboxLayout.JustifyCenter`, `FlexboxLayout.JustifyEnd`, `FlexboxLayout.JustifySpaceBetween`, `FlexboxLayout.JustifySpaceAround`, `FlexboxLayout.JustifySpaceEvenly`. |
| `alignItems` | choice | Where things are across the way. One of `FlexboxLayout.AlignAuto`, `FlexboxLayout.AlignStart`, `FlexboxLayout.AlignCenter`, `FlexboxLayout.AlignEnd`, `FlexboxLayout.AlignStretch`, `FlexboxLayout.AlignBaseline`, `FlexboxLayout.AlignSpaceBetween`, `FlexboxLayout.AlignSpaceAround`, `FlexboxLayout.AlignSpaceEvenly`. |
| `alignContent` | choice | Where the lines are, if there are several. One of `FlexboxLayout.AlignAuto`, `FlexboxLayout.AlignStart`, `FlexboxLayout.AlignCenter`, `FlexboxLayout.AlignEnd`, `FlexboxLayout.AlignStretch`, `FlexboxLayout.AlignBaseline`, `FlexboxLayout.AlignSpaceBetween`, `FlexboxLayout.AlignSpaceAround`, `FlexboxLayout.AlignSpaceEvenly`. |
| `gap` | real | The room between things. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `FlexboxLayout.alignSelf` | choice | Where this one is across the way. One of `FlexboxLayout.AlignAuto`, `FlexboxLayout.AlignStart`, `FlexboxLayout.AlignCenter`, `FlexboxLayout.AlignEnd`, `FlexboxLayout.AlignStretch`, `FlexboxLayout.AlignBaseline`, `FlexboxLayout.AlignSpaceBetween`, `FlexboxLayout.AlignSpaceAround`, `FlexboxLayout.AlignSpaceEvenly`. |

*Also there:* `columnGap`, `rowGap`.

## Layout

What a thing in a layout says about itself. It's written in that thing: `Layout.fillWidth: true`.

`import QtQuick.Layouts` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-layouts-layout.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `Layout.fillWidth` | bool | Whether it takes the room that's left. |
| `Layout.fillHeight` | bool | Whether it takes the height that's left. |
| `Layout.preferredWidth` | real | How wide it would like to be. Without it, its `implicitWidth`. |
| `Layout.preferredHeight` | real | How high it would like to be. |
| `Layout.minimumWidth` | real | Never less than that. |
| `Layout.minimumHeight` | real | Never lower than that. |
| `Layout.maximumWidth` | real | Never more than that. |
| `Layout.maximumHeight` | real | Never higher than that. |
| `Layout.alignment` | choice | Where it is in its cell: `Qt.AlignHCenter`, `Qt.AlignRight \| Qt.AlignVCenter`. Also `Qt.AlignLeft`, `Qt.AlignLeading`, `Qt.AlignRight`, `Qt.AlignTrailing`, `Qt.AlignJustify`, `Qt.AlignAbsolute`, `Qt.AlignTop`, `Qt.AlignBottom`, `Qt.AlignVCenter`, `Qt.AlignBaseline`, `Qt.AlignCenter`. |
| `Layout.margins` | real | Room around it. `Layout.topMargin` and so on for one side. |
| `Layout.row` | int | Its row in a `GridLayout`, if you don't want the order in the file. |
| `Layout.column` | int | Its column. |
| `Layout.rowSpan` | int | How many rows it goes over. |
| `Layout.columnSpan` | int | How many columns it goes over. |
| `Layout.horizontalStretchFactor` | int | How much of the free room it gets, compared to others. |

*Also there:* `Layout.bottomMargin`, `Layout.leftMargin`, `Layout.rightMargin`, `Layout.topMargin`, `Layout.useDefaultSizePolicy`, `Layout.verticalStretchFactor`.

## LayoutItemProxy

Stands for an item that is elsewhere, so that one item can be in two layouts and show in the one that's visible.

`import QtQuick.Layouts` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-layouts-layoutitemproxy.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | Item | The item it stands for. |

## SplitView

Things with a handle between them, to be moved by hand.

`import QtQuick.Controls` · has all that [`Container`](pages.md#container) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-splitview.html)

| Name | Kind | What it is |
|---|---|---|
| `orientation` | choice | Beside one another or below. One of `Qt.Horizontal`, `Qt.Vertical`. |
| `handle` | Component | What the handle looks like. |
| `resizing` | bool, read-only | Whether someone is moving it. |
| `saveState()` | function | What the handles look like now, to keep it. |
| `restoreState(state)` | function | Puts them back that way. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `SplitView.preferredWidth` | real | How wide a part begins. So with `preferredHeight`. |
| `SplitView.minimumWidth` | real | How small it can be made. |
| `SplitView.maximumWidth` | real | How large it can be made. |
| `SplitView.fillWidth` | bool | Whether it takes what the others leave. |

*Also there:* `SplitView.fillHeight`, `SplitView.maximumHeight`, `SplitView.minimumHeight`, `SplitView.preferredHeight`, `SplitView.view`.

```qml
SplitView {
    anchors.fill: parent

    Pane {
        SplitView.preferredWidth: 160
        Label { text: "Side" }
    }
    Pane {
        SplitView.fillWidth: true
        Label { text: "Content" }
    }
}
```

## SplitHandle

Tells the handle of a `SplitView` what is happening to it.

`import QtQuick.Controls` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-splithandle.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `SplitHandle.hovered` | bool, read-only | Whether the mouse is over it. |
| `SplitHandle.pressed` | bool, read-only | Whether it's being moved. |

## Flickable

A surface larger than its window, to move with a finger or the wheel. Set `contentWidth` and `contentHeight`.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-flickable.html)

| Name | Kind | What it is |
|---|---|---|
| `contentWidth` | real | How wide the surface is. |
| `contentHeight` | real | How high the surface is. |
| `contentX` | real | How far it's moved, from left to right. Setting it scrolls. |
| `contentY` | real | How far it's moved down. |
| `contentItem` | Item, read-only | The surface itself. |
| `flickableDirection` | choice | Which ways it can be moved. One of `Flickable.AutoFlickDirection`, `Flickable.HorizontalFlick`, `Flickable.VerticalFlick`, `Flickable.HorizontalAndVerticalFlick`, `Flickable.AutoFlickIfNeeded`. |
| `interactive` | bool | Whether it can be moved by hand. |
| `boundsBehavior` | choice | What happens at the end: stops, or goes a bit further and swings back. One of `Flickable.StopAtBounds`, `Flickable.DragOverBounds`, `Flickable.OvershootBounds`, `Flickable.DragAndOvershootBounds`. |
| `topMargin` | real | Room before the content. So with the other sides. |
| `moving` | bool, read-only | Whether it's moving, by hand or after a flick. |
| `dragging` | bool, read-only | Whether a finger is moving it. |
| `flicking` | bool, read-only | Whether it's gliding after a flick. |
| `atYBeginning` | bool, read-only | Whether it's at the top. |
| `atYEnd` | bool, read-only | Whether it's at the bottom. |
| `atXBeginning` | bool, read-only | Whether it's at the left end. |
| `atXEnd` | bool, read-only | Whether it's at the right end. |
| `visibleArea` | FlickableVisibleArea | Which part shows, from 0 to 1. For your own scroll bars. |
| `flickDeceleration` | real | How quickly it slows down. |
| `maximumFlickVelocity` | real | How fast it can get. |
| `pressDelay` | int | How long it waits before what's in it gets a press. |
| `pixelAligned` | bool | Whether it only moves by whole pixels. |
| `rebound` | Transition | How it swings back, a `Transition`. |
| `onMovementStarted` | signal | It has begun to move. |
| `onMovementEnded` | signal | It has come to rest. |
| `onFlickStarted` | signal | It was let go in motion. |
| `onFlickEnded` | signal | That is over. |
| `flick(xVelocity, yVelocity)` | function | Gives it a push. |
| `returnToBounds()` | function | Brings it back if it's beyond the end. |

*Also there:* `acceptedButtons`, `bottomMargin`, `boundsMovement`, `draggingHorizontally`, `draggingVertically`, `flickableChildren`, `flickableData`, `flickingHorizontally`, `flickingVertically`, `horizontalOvershoot`, `horizontalVelocity`, `leftMargin`, `movingHorizontally`, `movingVertically`, `originX`, `originY`, `rightMargin`, `synchronousDrag`, `verticalOvershoot`, `verticalVelocity`, `onDragEnded`, `onDragStarted`, `cancelFlick()`, `flickTo()`, `flickToChild()`, `positionViewAtChild()`, `resizeContent()`.

```qml
Flickable {
    anchors.fill: parent
    contentWidth: 1000
    contentHeight: 1000
    clip: true

    Rectangle {
        width: 1000
        height: 1000
        gradient: Gradient {
            GradientStop { position: 0; color: "#4fb8d8" }
            GradientStop { position: 1; color: "#c792ea" }
        }
    }
}
```

## ScrollView

A `Flickable` with scroll bars around one thing, such as a long text.

`import QtQuick.Controls` · has all that [`Pane`](pages.md#pane) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-scrollview.html)

| Name | Kind | What it is |
|---|---|---|
| `effectiveScrollBarWidth` | real, read-only | How much room its bar takes. |
| `effectiveScrollBarHeight` | real, read-only | How much room the lower one takes. |

```qml
ScrollView {
    id: scrollView
    anchors.fill: parent

    Label {
        width: scrollView.availableWidth
        wrapMode: Text.Wrap
        text: "A long text. ".repeat(200)
    }
}
```

## ScrollBar

A bar to scroll with. Put it into a `Flickable` or a list: `ScrollBar.vertical: ScrollBar {}`.

`import QtQuick.Controls` · has all that [`Control`](controls.md#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-scrollbar.html)

| Name | Kind | What it is |
|---|---|---|
| `policy` | choice | Whether it's always there, never, or when needed. One of `ScrollBar.AsNeeded`, `ScrollBar.AlwaysOff`, `ScrollBar.AlwaysOn`. |
| `position` | real | Where it is, from 0 to 1. |
| `size` | real | How large the handle is, from 0 to 1. |
| `active` | bool | Whether it's in use, and should be seen. |
| `interactive` | bool | Whether it can be pulled. |
| `orientation` | choice | Which way it goes. One of `Qt.Horizontal`, `Qt.Vertical`. |
| `stepSize` | real | How far one step goes. |
| `increase()` | function | One step on. |
| `decrease()` | function | One step back. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `ScrollBar.vertical` | ScrollBar | The bar at the side. |
| `ScrollBar.horizontal` | ScrollBar | The bar at the bottom. |

*Also there:* `horizontal`, `minimumSize`, `pressed`, `snapMode`, `vertical`, `visualPosition`, `visualSize`.

## ScrollIndicator

A thin line that only shows where one is. Used like `ScrollBar`.

`import QtQuick.Controls` · has all that [`Control`](controls.md#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-scrollindicator.html)

| Name | Kind | What it is |
|---|---|---|
| `position` | real | Where it is, from 0 to 1. |
| `size` | real | How large it is, from 0 to 1. |
| `active` | bool | Whether it should be seen. |
| `orientation` | choice | Which way it goes. One of `Qt.Horizontal`, `Qt.Vertical`. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `ScrollIndicator.vertical` | ScrollIndicator | The one at the side. |
| `ScrollIndicator.horizontal` | ScrollIndicator | The one at the bottom. |

*Also there:* `horizontal`, `minimumSize`, `vertical`, `visualPosition`, `visualSize`.
