<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Lists and their data

A list has a **model**, the data, and a **delegate**, the pattern for one row. It only makes the rows that can be seen, so it may have thousands.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[ItemView](#itemview) · [ListView](#listview) · [GridView](#gridview) · [TableView](#tableview) · [TreeView](#treeview) · [HorizontalHeaderView](#horizontalheaderview) · [VerticalHeaderView](#verticalheaderview) · [PathView](#pathview) · [Repeater](#repeater) · [ListModel](#listmodel) · [ListElement](#listelement) · [ItemDelegate](#itemdelegate) · [CheckDelegate](#checkdelegate) · [RadioDelegate](#radiodelegate) · [SwitchDelegate](#switchdelegate) · [SwipeDelegate](#swipedelegate) · [TableViewDelegate](#tableviewdelegate) · [TreeViewDelegate](#treeviewdelegate) · [SortFilterProxyModel](#sortfilterproxymodel) · [ValueFilter](#valuefilter) · [RangeFilter](#rangefilter) · [RegExpFilter](#regexpfilter) · [FunctionFilter](#functionfilter) · [AllOfFilter](#alloffilter) · [AnyOfFilter](#anyoffilter) · [RoleSorter](#rolesorter) · [StringSorter](#stringsorter) · [FunctionSorter](#functionsorter) · [DelegateModel](#delegatemodel) · [DelegateModelGroup](#delegatemodelgroup) · [DelegateChooser](#delegatechooser) · [DelegateChoice](#delegatechoice) · [ObjectModel](#objectmodel) · [Instantiator](#instantiator) · [ItemSelectionModel](#itemselectionmodel) · [SelectionRectangle](#selectionrectangle) · [ViewTransition](#viewtransition)

## ItemView

What `ListView` and `GridView` have in common.

`import QtQuick` · has all that [`Flickable`](layout.md#flickable) has

| Name | Kind | What it is |
|---|---|---|
| `model` | var | The data: a number, a list of texts or objects, a `ListModel`, or a model from C++. |
| `delegate` | Component | The pattern for one entry. It gets `index`, and `modelData` or the parts of the entry, as `required property`. |
| `count` | int, read-only | How many entries there are. |
| `currentIndex` | int | Which one is the current one. |
| `currentItem` | Item, read-only | The row of it. |
| `highlight` | Component | What marks the current one. |
| `highlightFollowsCurrentItem` | bool | Whether it moves there by itself. |
| `highlightMoveDuration` | int | How long that takes, in milliseconds. |
| `header` | Component | Something before the first entry. |
| `footer` | Component | Something after the last. |
| `cacheBuffer` | int | How many pixels beyond the edge rows are kept ready. |
| `reuseItems` | bool | Whether rows are used again for other entries. Quicker, but they keep what was in them. |
| `layoutDirection` | choice | From left to right, or from right to left. One of `Qt.LeftToRight`, `Qt.RightToLeft`, `Qt.LayoutDirectionAuto`. |
| `verticalLayoutDirection` | choice | From top to bottom, or from bottom to top, as in a chat. One of `ItemView.TopToBottom`, `ItemView.BottomToTop`. |
| `keyNavigationEnabled` | bool | Whether the arrow keys move the current one. |
| `keyNavigationWraps` | bool | Whether they go on at the other end. |
| `add` | Transition | How a new entry comes, a `Transition`. |
| `remove` | Transition | How one goes. |
| `move` | Transition | How one changes its place. |
| `displaced` | Transition | How the others make room. |
| `populate` | Transition | How the first ones come. |
| `positionViewAtIndex(index, mode)` | function | Scrolls to an entry: `positionViewAtIndex(5, ListView.Center)`. |
| `positionViewAtBeginning()` | function | Scrolls to the top. |
| `positionViewAtEnd()` | function | Scrolls to the bottom. |
| `itemAtIndex(index)` | function | The row of an entry, or null if it isn't made. |
| `indexAt(x, y)` | function | The number of the entry at a point. |
| `itemAt(x, y)` | function | The row at a point. |
| `forceLayout()` | function | Places the rows now. |

*Also there:* `addDisplaced`, `delegateModelAccess`, `displayMarginBeginning`, `displayMarginEnd`, `footerItem`, `headerItem`, `highlightItem`, `highlightRangeMode`, `moveDisplaced`, `preferredHighlightBegin`, `preferredHighlightEnd`, `removeDisplaced`.

## ListView

Rows below one another, or beside.

`import QtQuick` · has all that [`ItemView`](#itemview) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-listview.html)

| Name | Kind | What it is |
|---|---|---|
| `spacing` | real | The room between rows. |
| `orientation` | choice | Below one another, or beside. One of `ListView.Horizontal`, `ListView.Vertical`. |
| `section` | ViewSection | Groups with headings: `section.property: "kind"`, `section.delegate: Label { … }`. |
| `currentSection` | string, read-only | The group at the top. |
| `snapMode` | choice | Whether it stops at whole rows, or goes one at a time, for pages. One of `ListView.NoSnap`, `ListView.SnapToItem`, `ListView.SnapOneItem`. |
| `headerPositioning` | choice | Whether the header scrolls away or stays. One of `ListView.InlineHeader`, `ListView.OverlayHeader`, `ListView.PullBackHeader`. |
| `footerPositioning` | choice | The same for the footer. One of `ListView.InlineFooter`, `ListView.OverlayFooter`, `ListView.PullBackFooter`. |
| `incrementCurrentIndex()` | function | Goes on to the next. |
| `decrementCurrentIndex()` | function | Goes back to the one before. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `ListView.view` | ListView | The list a row is in: `width: ListView.view.width`. |
| `ListView.isCurrentItem` | bool, read-only | Whether a row is the current one. |
| `ListView.section` | string, read-only | The group a row is in. |
| `ListView.previousSection` | string, read-only | The group of the row before. |
| `ListView.nextSection` | string, read-only | The group of the row after. |
| `ListView.delayRemove` | bool | Keeps a row a while longer when it's removed. For animations. |

*Also there:* `highlightMoveVelocity`, `highlightResizeDuration`, `highlightResizeVelocity`, `ListView.onAdd`, `ListView.onPooled`, `ListView.onRemove`, `ListView.onReused`.

```qml
ListView {
    anchors.fill: parent
    clip: true
    spacing: 4

    model: ListModel {
        ListElement { name: "Ada"; city: "London" }
        ListElement { name: "Grace"; city: "New York" }
        ListElement { name: "Hedy"; city: "Vienna" }
    }
    delegate: ItemDelegate {
        id: entry
        required property string name
        required property string city
        width: ListView.view.width
        contentItem: Column {
            Label { text: entry.name; font.bold: true }
            Label { text: entry.city; opacity: 0.6 }
        }
    }
}
```

## GridView

Tiles, all of one size.

`import QtQuick` · has all that [`ItemView`](#itemview) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-gridview.html)

| Name | Kind | What it is |
|---|---|---|
| `cellWidth` | real | How wide a tile is, with its margins. |
| `cellHeight` | real | How high a tile is. |
| `flow` | choice | Whether it fills the rows first, or the columns. One of `GridView.FlowLeftToRight`, `GridView.FlowTopToBottom`. |
| `snapMode` | choice | Whether it stops at whole rows. One of `GridView.NoSnap`, `GridView.SnapToRow`, `GridView.SnapOneRow`. |
| `moveCurrentIndexLeft()` | function | Goes one to the left. So with `Right`, `Up` and `Down`. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `GridView.view` | GridView | The grid a tile is in: `GridView.view.cellWidth`. |
| `GridView.isCurrentItem` | bool, read-only | Whether a tile is the current one. |

*Also there:* `moveCurrentIndexDown()`, `moveCurrentIndexRight()`, `moveCurrentIndexUp()`, `GridView.delayRemove`, `GridView.nextSection`, `GridView.previousSection`, `GridView.section`, `GridView.onAdd`, `GridView.onPooled`, `GridView.onRemove`, `GridView.onReused`.

```qml
GridView {
    id: tiles
    anchors.fill: parent
    clip: true
    cellWidth: width / Math.max(2, Math.floor(width / 140))
    cellHeight: cellWidth
    model: 30

    delegate: Item {
        id: tile
        required property int index
        width: GridView.view.cellWidth
        height: GridView.view.cellHeight

        Rectangle {
            anchors.fill: parent
            anchors.margins: 6
            radius: 12
            color: Qt.hsla(tile.index / 30, 0.5, 0.6, 1)
        }
    }
}
```

## TableView

Rows and columns of cells. For large tables; it only makes what can be seen.

`import QtQuick` · has all that [`Flickable`](layout.md#flickable) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-tableview.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | var | The data. A plain list has one column; for more, a model from C++. |
| `delegate` | Component | What a cell looks like. It gets `row` and `column`. It needs an `implicitWidth` and `implicitHeight`. |
| `rows` | int, read-only | How many rows. |
| `columns` | int, read-only | How many columns. |
| `columnWidthProvider` | var | A function that gives the width of a column. |
| `rowHeightProvider` | var | A function that gives the height of a row. |
| `columnSpacing` | real | The room between columns. |
| `rowSpacing` | real | The room between rows. |
| `alternatingRows` | bool | Whether every other row has another color. |
| `resizableColumns` | bool | Whether columns can be pulled wider. |
| `resizableRows` | bool | Whether rows can be pulled higher. |
| `selectionModel` | ItemSelectionModel | An `ItemSelectionModel` that keeps what's selected. |
| `selectionBehavior` | choice | Whether cells, rows or columns are selected. One of `TableView.SelectionDisabled`, `TableView.SelectCells`, `TableView.SelectRows`, `TableView.SelectColumns`. |
| `editTriggers` | choice | What begins editing a cell. One of `TableView.NoEditTriggers`, `TableView.SingleTapped`, `TableView.DoubleTapped`, `TableView.SelectedTapped`, `TableView.EditKeyPressed`, `TableView.AnyKeyPressed`. |
| `syncView` | TableView | Another table whose size and place this one follows. For headings. |
| `currentRow` | int, read-only | The row of the current cell. |
| `currentColumn` | int, read-only | The column of the current cell. |
| `topRow` | int, read-only | The first row that shows. So with `bottomRow`, `leftColumn` and `rightColumn`. |
| `positionViewAtCell(column, row, mode, offset, subRect)` | function | Scrolls to a cell. |
| `positionViewAtRow(row, mode, offset, subRect)` | function | Scrolls to a row. |
| `cellAtPosition(x, y, includeSpacing)` | function | The cell at a point. |
| `itemAtCell(column, row)` | function | What was made for a cell. |
| `forceLayout()` | function | Places the cells again, after a width has changed. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `TableView.view` | TableView | The table a cell is in. |
| `TableView.editDelegate` | Component | What a cell looks like while it's edited. |

*Also there:* `animate`, `bottomRow`, `contentHeight`, `contentWidth`, `delegateModelAccess`, `keyNavigationEnabled`, `leftColumn`, `pointerNavigationEnabled`, `reuseItems`, `rightColumn`, `selectionMode`, `syncDirection`, `onColumnMoved`, `onRowMoved`, `cellAtIndex()`, `cellAtPos()`, `clearColumnReordering()`, `clearColumnWidths()`, `clearRowHeights()`, `clearRowReordering()`, `closeEditor()`, `columnAtIndex()`, `columnWidth()`, `edit()`, `explicitColumnWidth()`, `explicitRowHeight()`, `itemAtIndex()`, `modelIndex()`, `positionViewAtColumn()`, `positionViewAtIndex()`, `rowAtIndex()`, `rowHeight()`, `TableView.onCommit`, `TableView.onPooled`, `TableView.onReused`.

```qml
TableView {
    anchors.fill: parent
    clip: true
    columnSpacing: 1
    rowSpacing: 1
    columnWidthProvider: column => 110
    rowHeightProvider: row => 40

    model: 200
    delegate: Rectangle {
        id: cell
        required property int row
        implicitWidth: 110
        implicitHeight: 40
        color: row % 2 ? "#e9f4f8" : "white"
        Text { anchors.centerIn: parent; text: "Row " + cell.row }
    }
}
```

## TreeView

A table whose rows open and close.

`import QtQuick` · has all that [`TableView`](#tableview) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-treeview.html)

| Name | Kind | What it is |
|---|---|---|
| `rootIndex` | index | Where the tree begins. |
| `onExpanded` | signal (row, depth) | A row was opened. |
| `onCollapsed` | signal (row, recursively) | A row was closed. |
| `expand(row)` | function | Opens a row. |
| `collapse(row)` | function | Closes a row. |
| `toggleExpanded(row)` | function | Opens or closes it. |
| `expandRecursively(row, depth)` | function | Opens a row and all in it. |
| `isExpanded(row)` | function | Whether a row is open. |

*Also there:* `cellAtIndex()`, `collapseRecursively()`, `depth()`, `expandToIndex()`, `modelIndex()`.

## HorizontalHeaderView

The headings above a `TableView`. `syncView` is the table they belong to.

`import QtQuick.Controls` · has all that [`TableView`](#tableview) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-horizontalheaderview.html)

| Name | Kind | What it is |
|---|---|---|
| `textRole` | string | Which part of the data they show. |
| `movableColumns` | bool | Whether columns can be moved by pulling at the headings. |

## VerticalHeaderView

The headings at the side of a `TableView`. `syncView` is the table they belong to.

`import QtQuick.Controls` · has all that [`TableView`](#tableview) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-verticalheaderview.html)

| Name | Kind | What it is |
|---|---|---|
| `movableRows` | bool | Whether rows can be moved by pulling at the headings. |

*Also there:* `textRole`.

## PathView

Entries along a curve, for carousels and wheels.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathview.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | var | The data. |
| `delegate` | Component | The pattern for one entry. |
| `path` | Path | The curve, a `Path`. |
| `pathItemCount` | int | How many can be seen at a time. |
| `currentIndex` | int | Which one is the current one. |
| `offset` | real | How far it has been turned. |
| `snapMode` | choice | Whether it stops at whole entries. One of `PathView.NoSnap`, `PathView.SnapToItem`, `PathView.SnapOneItem`. |
| `preferredHighlightBegin` | real | Where the current one goes, from 0 to 1. |
| `preferredHighlightEnd` | real | To where that reaches. |
| `highlightRangeMode` | choice | Whether the current one has to stay there. One of `PathView.NoHighlightRange`, `PathView.ApplyRange`, `PathView.StrictlyEnforceRange`. |
| `interactive` | bool | Whether it can be moved by hand. |
| `moving` | bool, read-only | Whether it's moving. |
| `incrementCurrentIndex()` | function | Goes on to the next. |
| `decrementCurrentIndex()` | function | Goes back to the one before. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `PathView.isCurrentItem` | bool, read-only | Whether an entry is the current one. |
| `PathView.onPath` | bool, read-only | Whether an entry is on the curve now. |
| `PathView.view` | PathView | The view it's in. |

*Also there:* `cacheItemCount`, `count`, `currentItem`, `dragMargin`, `dragging`, `flickDeceleration`, `flicking`, `highlight`, `highlightItem`, `highlightMoveDuration`, `maximumFlickVelocity`, `movementDirection`, `onDragEnded`, `onDragStarted`, `onFlickEnded`, `onFlickStarted`, `onMovementEnded`, `onMovementStarted`, `indexAt()`, `itemAt()`, `itemAtIndex()`, `positionViewAtIndex()`.

```qml
PathView {
    id: carousel
    width: parent.width
    height: 160
    model: 7
    pathItemCount: 5
    preferredHighlightBegin: 0.5
    preferredHighlightEnd: 0.5

    path: Path {
        startX: 0; startY: 80
        PathLine { x: carousel.width; y: 80 }
    }
    delegate: Rectangle {
        id: slide
        required property int index
        width: 100
        height: 140
        radius: 12
        scale: PathView.isCurrentItem ? 1 : 0.8
        color: Qt.hsla(index / 7, 0.5, 0.6, 1)
        Text { anchors.centerIn: parent; text: slide.index + 1; font.pixelSize: 32; color: "white" }
        Behavior on scale { NumberAnimation { duration: 150 } }
    }
}
```

## Repeater

Makes the same thing once for each entry, all of them at once. For a few dozen; for more, a `ListView`.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-repeater.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | var | The data, or simply how many. |
| `delegate` | Component | The pattern. It can also just be written inside. |
| `count` | int, read-only | How many there are. |
| `onItemAdded` | signal (index, item) | One was made. |
| `onItemRemoved` | signal (index, item) | One was taken away. |
| `itemAt(index)` | function | The one with a number. |

*Also there:* `delegateModelAccess`.

```qml
Column {
    spacing: 6

    Repeater {
        model: ["One", "Two", "Three"]
        Text {
            required property string modelData
            text: modelData
        }
    }
}
```

## ListModel

Data for a list, to change while the app runs. In Facet, rows added by the running app don't survive an edit; see [the manual](../MANUAL.md#what-stays).

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-listmodel.html)

| Name | Kind | What it is |
|---|---|---|
| `count` | int, read-only | How many entries it has. |
| `dynamicRoles` | bool | Whether entries may have different parts. Slower. |
| `append()` | function | Adds one at the end: `append({ name: "Ada" })`. |
| `insert()` | function | Adds one at a place. |
| `get(index)` | function | The one with a number: `get(0).name`. |
| `set(index, value)` | function | Changes several parts of one. |
| `setProperty(index, property, value)` | function | Changes a part of one: `setProperty(0, "name", "Grace")`. |
| `move(from, to, count)` | function | Moves some. |
| `remove()` | function | Takes one out, or several. |
| `clear()` | function | Takes all out. |

*Also there:* `sync()`.

```qml
ListModel {
    id: people
    ListElement { name: "Ada"; age: 36 }
    ListElement { name: "Grace"; age: 85 }
}
```

## ListElement

An entry written into a `ListModel`. You name its parts yourself. Only plain values, no calculations.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-listelement.html)

```qml
ListModel {
    id: people
    ListElement { name: "Ada"; age: 36 }
    ListElement { name: "Grace"; age: 85 }
}
```

## ItemDelegate

A row with a text and an icon, to press.

`import QtQuick.Controls` · has all that [`AbstractButton`](controls.md#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-itemdelegate.html)

| Name | Kind | What it is |
|---|---|---|
| `highlighted` | bool | Whether it's marked as the current one. |

```qml
ListView {
    anchors.fill: parent
    clip: true
    model: ["Apple", "Banana", "Cherry"]

    delegate: ItemDelegate {
        required property string modelData
        width: ListView.view.width
        text: modelData
        onClicked: console.log(text)
    }
    ScrollBar.vertical: ScrollBar {}
}
```

## CheckDelegate

A row with a check mark.

`import QtQuick.Controls` · has all that [`ItemDelegate`](#itemdelegate) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-checkdelegate.html)

| Name | Kind | What it is |
|---|---|---|
| `checkState` | choice | Unchecked, checked, or in between. One of `Qt.Unchecked`, `Qt.PartiallyChecked`, `Qt.Checked`. |
| `tristate` | bool | Whether there is an in between. |

*Also there:* `nextCheckState`.

## RadioDelegate

A row of which one can be chosen.

`import QtQuick.Controls` · has all that [`ItemDelegate`](#itemdelegate) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-radiodelegate.html)

## SwitchDelegate

A row with a switch.

`import QtQuick.Controls` · has all that [`ItemDelegate`](#itemdelegate) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-switchdelegate.html)

| Name | Kind | What it is |
|---|---|---|
| `position` | real | Where its knob is, from 0 to 1. |

*Also there:* `visualPosition`.

## SwipeDelegate

A row to swipe aside, with something behind it.

`import QtQuick.Controls` · has all that [`ItemDelegate`](#itemdelegate) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-swipedelegate.html)

| Name | Kind | What it is |
|---|---|---|
| `swipe` | Swipe | What's behind: `swipe.right`, `swipe.left`, `swipe.behind`. `swipe.position` says how far, `swipe.close()` brings it back, `swipe.onCompleted` runs when it's all the way. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `SwipeDelegate.pressed` | bool, read-only | Whether something behind it is pressed. |
| `SwipeDelegate.onClicked` | signal | Something behind it was pressed. |

```qml
ListView {
    id: swipeList
    anchors.fill: parent
    clip: true

    model: ListModel {
        ListElement { name: "Swipe me to the left" }
        ListElement { name: "Me too" }
    }
    delegate: SwipeDelegate {
        id: row
        required property string name
        required property int index
        width: ListView.view.width
        text: name
        swipe.right: Button {
            height: parent.height
            anchors.right: parent.right
            text: "Delete"
            onClicked: (row.ListView.view.model as ListModel).remove(row.index)
        }
    }
}
```

## TableViewDelegate

A cell with the look of the style.

`import QtQuick.Controls` · has all that [`ItemDelegate`](#itemdelegate) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-tableviewdelegate.html)

| Name | Kind | What it is |
|---|---|---|
| `current` | bool | Whether it's the current cell. |
| `selected` | bool | Whether it's selected. |
| `editing` | bool | Whether it's being edited. |
| `tableView` | TableView | The table it's in. |

*Also there:* `column`, `model`, `row`.

## TreeViewDelegate

A cell of a `TreeView`, with the arrow to open it.

`import QtQuick.Controls` · has all that [`ItemDelegate`](#itemdelegate) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-treeviewdelegate.html)

| Name | Kind | What it is |
|---|---|---|
| `expanded` | bool | Whether it's open. |
| `hasChildren` | bool | Whether there's something in it. |
| `depth` | int | How deep it is. |
| `indentation` | real | How far each level is moved in. |
| `current` | bool | Whether it's the current cell. |
| `selected` | bool | Whether it's selected. |

*Also there:* `model`, `row`, `editing`, `isTreeNode`, `leftMargin`, `rightMargin`, `treeView`.

## SortFilterProxyModel

Shows another model sorted, and only what fits. New in Qt 6.10.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-sortfilterproxymodel.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | model | The model with the data. |
| `filters` | list of FilterBase | Which entries fit, for example a `ValueFilter`. |
| `sorters` | list of SorterBase | How they're sorted, for example a `RoleSorter`. |
| `invalidate()` | function | Looks at everything again. |

*Also there:* `autoAcceptChildRows`, `dynamicSortFilter`, `recursiveFiltering`, `mapFromSource()`, `mapToSource()`, `sourceModel`, `mapSelectionFromSource()`, `mapSelectionToSource()`.

## ValueFilter

Lets through entries of which a part has a certain value.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-valuefilter.html)

| Name | Kind | What it is |
|---|---|---|
| `roleName` | string | Which part. |
| `value` | var | Which value. |

*Also there:* `column`, `enabled`, `inverted`.

## RangeFilter

Lets through entries of which a part is in a range.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-rangefilter.html)

| Name | Kind | What it is |
|---|---|---|
| `roleName` | string | Which part. |
| `minimum` | var | From. |
| `maximum` | var | To. |

*Also there:* `exclusive()`, `column`, `enabled`, `inverted`.

## RegExpFilter

Lets through entries of which a part fits a pattern.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-regexpfilter.html)

| Name | Kind | What it is |
|---|---|---|
| `roleName` | string | Which part. |
| `regExp` | regular expression | The pattern: `/^A/i`. |

*Also there:* `column`, `enabled`, `inverted`.

## FunctionFilter

Lets through what a function says.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-functionfilter.html)

*Also there:* `column`, `enabled`, `inverted`.

## AllOfFilter

Lets through what fits all the filters in it.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-alloffilter.html)

| Name | Kind | What it is |
|---|---|---|
| `filters` | list of FilterBase | Those. |

*Also there:* `column`, `enabled`, `inverted`.

## AnyOfFilter

Lets through what fits one of the filters in it.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-anyoffilter.html)

| Name | Kind | What it is |
|---|---|---|
| `filters` | list of FilterBase | Those. |

*Also there:* `column`, `enabled`, `inverted`.

## RoleSorter

Sorts by a part of the entries.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-rolesorter.html)

| Name | Kind | What it is |
|---|---|---|
| `roleName` | string | Which part. |
| `sortOrder` | choice | Up or down: `Qt.DescendingOrder`. Also `Qt.AscendingOrder`. |
| `priority` | int | Which sorter counts first, if there are several. |

*Also there:* `column`, `enabled`.

## StringSorter

Sorts texts the way people do.

`import QtQml.Models` · has all that [`RoleSorter`](#rolesorter) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-stringsorter.html)

| Name | Kind | What it is |
|---|---|---|
| `caseSensitivity` | choice | Whether capitals matter. One of `Qt.CaseInsensitive`, `Qt.CaseSensitive`. |
| `numericMode` | bool | Whether 10 comes after 9. |
| `ignorePunctuation` | bool | Whether signs don't matter. |

*Also there:* `locale`.

## FunctionSorter

Sorts as a function says.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-functionsorter.html)

| Name | Kind | What it is |
|---|---|---|
| `sortOrder` | choice | Up or down: `Qt.DescendingOrder`. Also `Qt.AscendingOrder`. |
| `priority` | int | Which sorter counts first, if there are several. |

*Also there:* `column`, `enabled`.

## DelegateModel

A model that already has its delegate. To filter, group or move rows by hand.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-delegatemodel.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | var | The data. |
| `delegate` | Component | The pattern for one entry. |
| `items` | DelegateModelGroup | All entries. |
| `groups` | list of DelegateModelGroup | Groups of your own. |
| `filterOnGroup` | string | Shows only one group. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `DelegateModel.itemsIndex` | int, read-only | The number among all entries. |

*Also there:* `delegateModelAccess`, `parts`, `persistedItems`, `rootIndex`, `modelIndex()`, `count`, `onUpdateItemProperties`, `DelegateModel.groups`, `DelegateModel.inItems`, `DelegateModel.inPersistedItems`, `DelegateModel.isUnresolved`, `DelegateModel.model`, `DelegateModel.persistedItemsIndex`.

## DelegateModelGroup

A group of entries in a `DelegateModel`.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-delegatemodelgroup.html)

| Name | Kind | What it is |
|---|---|---|
| `name` | string | What it's called. |
| `includeByDefault` | bool | Whether new entries are in it. |
| `count` | int, read-only | How many it has. |
| `get(index)` | function | The one with a number. |
| `move()` | function | Moves some. |
| `remove()` | function | Takes some out. |

*Also there:* `addGroups()`, `create()`, `insert()`, `removeGroups()`, `resolve()`.

## DelegateChooser

Another delegate for each kind of entry.

`import QtQml.Models` · has all that [`Component`](logic.md#component) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-delegatechooser.html)

| Name | Kind | What it is |
|---|---|---|
| `role` | string | The part of an entry that says which. |
| `choices` | list of DelegateChoice | The `DelegateChoice` objects. |

## DelegateChoice

One of them.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-delegatechoice.html)

| Name | Kind | What it is |
|---|---|---|
| `roleValue` | var | For entries with this value. |
| `row` | int | Or for this row. |
| `column` | int | Or for this column. |
| `index` | int | Or for this number. |
| `delegate` | Component | The pattern. |

## ObjectModel

A model made of items that are written down one by one.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-objectmodel.html)

| Name | Kind | What it is |
|---|---|---|
| `count` | int, read-only | How many. |
| `append(object)` | function | Adds one. |
| `get(index)` | function | The one with a number. |
| `insert(index, object)` | function | Adds one at a place. |
| `move(from, to, n)` | function | Moves one. |
| `remove(index, n)` | function | Takes one out. |
| `clear()` | function | Takes all out. |

*Also there:* `children`, `onUpdateItemProperties`.

## Instantiator

Like `Repeater` for things that aren't items, such as menu entries.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-instantiator.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | var | The data, or simply how many. |
| `delegate` | Component | The pattern. |
| `active` | bool | Whether they should be there. |
| `count` | int, read-only | How many there are. |
| `onObjectAdded` | signal (index, object) | One was made. |
| `onObjectRemoved` | signal (index, object) | One was taken away. |
| `objectAt(index)` | function | The one with a number. |

*Also there:* `asynchronous`, `delegateModelAccess`, `object`.

## ItemSelectionModel

Keeps what is selected in a table or a tree.

`import QtQml.Models` · [Qt's page](https://doc.qt.io/qt-6/qml-qtqml-models-itemselectionmodel.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | model | Of which data. |
| `currentIndex` | index | The current entry. |
| `hasSelection` | bool, read-only | Whether something is selected. |
| `selectedIndexes` | ModelIndexList | What is selected. |
| `select(index, command)` | function | Selects something. |
| `clear()` | function | Selects nothing. |
| `isSelected(index)` | function | Whether one is selected. |

*Also there:* `selection`, `clearCurrentIndex()`, `clearSelection()`, `columnIntersectsSelection()`, `isColumnSelected()`, `isRowSelected()`, `reset()`, `rowIntersectsSelection()`, `selectedColumns()`, `selectedRows()`.

## SelectionRectangle

Lets cells of a table be selected by pulling a rectangle.

`import QtQuick.Controls` · has all that [`Control`](controls.md#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-selectionrectangle.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | Item | The table. |
| `selectionMode` | choice | Whether it begins at once or after holding. One of `SelectionRectangle.Drag`, `SelectionRectangle.PressAndHold`, `SelectionRectangle.Auto`. |
| `active` | bool, read-only | Whether there is one. |

*Also there:* `bottomRightHandle`, `dragging`, `topLeftHandle`.

## ViewTransition

Tells the transitions of a list which row they are about.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-viewtransition.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `ViewTransition.index` | int, read-only | The number of the row. |
| `ViewTransition.destination` | point, read-only | Where it goes. |
| `ViewTransition.targetIndexes` | list of int | The numbers of all that change. |
