<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Windows, pages, menus and dialogs

What holds the rest together.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[Window](#window) · [ApplicationWindow](#applicationwindow) · [Pane](#pane) · [Frame](#frame) · [GroupBox](#groupbox) · [Page](#page) · [Container](#container) · [StackView](#stackview) · [SwipeView](#swipeview) · [TabBar](#tabbar) · [TabButton](#tabbutton) · [ToolBar](#toolbar) · [Popup](#popup) · [Dialog](#dialog) · [DialogButtonBox](#dialogbuttonbox) · [Drawer](#drawer) · [Menu](#menu) · [MenuItem](#menuitem) · [MenuSeparator](#menuseparator) · [MenuBar](#menubar) · [MenuBarItem](#menubaritem) · [ContextMenu](#contextmenu) · [ToolTip](#tooltip) · [Overlay](#overlay) · [FileDialog](#filedialog) · [FolderDialog](#folderdialog) · [ColorDialog](#colordialog) · [FontDialog](#fontdialog) · [MessageDialog](#messagedialog)

## Window

A window. On a phone there's one that fills the screen.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-window.html)

| Name | Kind | What it is |
|---|---|---|
| `visible` | bool | Whether it's there. A window begins hidden: `visible: true`. |
| `title` | string | What its title bar says. |
| `width` | int | Its width. On a phone it's the screen's. |
| `height` | int | Its height. |
| `minimumWidth` | int | How small it can be made. So with the height and the maximum. |
| `color` | color | Its background. |
| `visibility` | choice | Normal, minimized, maximized, or over the whole screen. One of `Window.Hidden`, `Window.AutomaticVisibility`, `Window.Windowed`, `Window.Minimized`, `Window.Maximized`, `Window.FullScreen`. |
| `flags` | choice | What kind of window: `Qt.FramelessWindowHint`, `Qt.WindowStaysOnTopHint`. |
| `modality` | choice | Whether others wait until it's closed. One of `Qt.NonModal`, `Qt.WindowModal`, `Qt.ApplicationModal`. |
| `active` | bool, read-only | Whether it's in front. |
| `activeFocusItem` | Item, read-only | The item with the keyboard. |
| `transientParent` | Window | The window it belongs to. |
| `opacity` | real | How see-through it is. |
| `onClosing` | signal (close) | Someone wants to close it. `close.accepted = false` keeps it open. |
| `show()` | function | Shows it. |
| `showFullScreen()` | function | Shows it over the whole screen. |
| `showMaximized()` | function | Shows it as large as there is room. |
| `showMinimized()` | function | Puts it away. |
| `showNormal()` | function | Shows it at its size. |
| `close()` | function | Closes it. |
| `hide()` | function | Hides it. |
| `raise()` | function | Puts it above the others. |
| `requestActivate()` | function | Asks for the keyboard. |
| `startSystemMove()` | function | Lets the system move it with the mouse, for windows without a frame. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `Window.window` | Window | The window an item is in: `Window.window`. |
| `Window.width` | int, read-only | The width of that window. |
| `Window.height` | int, read-only | The height of that window. |
| `Window.active` | bool, read-only | Whether that window is in front. |

*Also there:* `screen`, `applyWindowVisibility()`, `updateTransientParent()`, `contentItem`, `devicePixelRatio`, `palette`, `contentOrientation`, `maximumHeight`, `maximumWidth`, `minimumHeight`, `x`, `y`, `alert()`, `lower()`, `startSystemResize()`, `Window.activeFocusItem`, `Window.contentItem`, `Window.visibility`, `Window.windowChange()`.

```qml
Window {
    id: other // other.show()
    width: 320
    height: 240
    title: "Another window"
}
```

## ApplicationWindow

A window with places for a menu, a title bar and a bar at the bottom. Most apps begin with one.

`import QtQuick.Controls` · has all that [`Window`](#window) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-applicationwindow.html)

| Name | Kind | What it is |
|---|---|---|
| `header` | Item | The bar at the top, often a `ToolBar`. |
| `footer` | Item | The bar at the bottom, often a `TabBar`. |
| `menuBar` | Item | The menu bar. |
| `background` | Item | What is behind it all. |
| `contentItem` | Item, read-only | What is between the bars. |
| `font` | font | The font for all controls in it. |
| `palette` | Palette | The colors for all controls in it. |
| `locale` | Locale | How controls write numbers and dates. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `ApplicationWindow.window` | ApplicationWindow | The window an item is in. |

*Also there:* `activeFocusControl`, `bottomPadding`, `contentData`, `leftPadding`, `rightPadding`, `topPadding`, `ApplicationWindow.activeFocusControl`, `ApplicationWindow.contentItem`, `ApplicationWindow.footer`, `ApplicationWindow.header`, `ApplicationWindow.menuBar`.

## Pane

A background in the color of the app, with some room at the edges.

`import QtQuick.Controls` · has all that [`Control`](controls.md#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-pane.html)

| Name | Kind | What it is |
|---|---|---|
| `contentWidth` | real | How wide the content is. |
| `contentHeight` | real | How high the content is. |

*Also there:* `contentChildren`, `contentData`.

```qml
Pane {
    width: 240
    height: 120
    Label { text: "In a pane" }
}
```

## Frame

A `Pane` with a line around it.

`import QtQuick.Controls` · has all that [`Pane`](#pane) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-frame.html)

```qml
Frame {
    Label { text: "In a frame" }
}
```

## GroupBox

A `Frame` with a title.

`import QtQuick.Controls` · has all that [`Frame`](#frame) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-groupbox.html)

| Name | Kind | What it is |
|---|---|---|
| `title` | string | What it says. |
| `label` | Item | The title itself. Replace it for another look. |

```qml
GroupBox {
    title: "Options"
    Column {
        CheckBox { text: "Sound" }
        CheckBox { text: "Vibration" }
    }
}
```

## Page

A page with a title and its own bars.

`import QtQuick.Controls` · has all that [`Pane`](#pane) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-page.html)

| Name | Kind | What it is |
|---|---|---|
| `title` | string | Its title. Others can show it: `stack.currentItem.title`. |
| `header` | Item | The bar at its top. |
| `footer` | Item | The bar at its bottom. |

## Container

What `TabBar`, `SwipeView` and others have in common: things in it can be counted and changed.

`import QtQuick.Controls` · has all that [`Control`](controls.md#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-container.html)

| Name | Kind | What it is |
|---|---|---|
| `count` | int, read-only | How many are in it. |
| `currentIndex` | int | Which one is chosen. |
| `currentItem` | Item, read-only | That one. |
| `addItem(item)` | function | Adds one at the end. |
| `insertItem(index, item)` | function | Adds one at a place. |
| `moveItem(from, to)` | function | Moves one. |
| `removeItem(item)` | function | Takes one out and throws it away. |
| `takeItem(index)` | function | Takes one out and gives it to you. |
| `itemAt(index)` | function | The one with a number. |
| `incrementCurrentIndex()` | function | Goes on to the next. |
| `decrementCurrentIndex()` | function | Goes back to the one before. |

*Also there:* `contentChildren`, `contentData`, `contentHeight`, `contentModel`, `contentWidth`.

## StackView

Pages on each other. `push` puts one on top, `pop` takes it off.

`import QtQuick.Controls` · has all that [`Control`](controls.md#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-stackview.html)

| Name | Kind | What it is |
|---|---|---|
| `initialItem` | var | The first page. |
| `currentItem` | Item, read-only | The page on top. |
| `depth` | int, read-only | How many there are. |
| `empty` | bool, read-only | Whether there are none. |
| `busy` | bool, read-only | Whether one is just coming or going. |
| `pushEnter` | Transition | How a new page comes, a `Transition`. `pushExit` is how the one below goes. |
| `popEnter` | Transition | How the page below comes back. `popExit` is how the upper one goes. |
| `push()` | function | Puts a page on top, with values if you like: `push("Page.qml", { title: "Hi" })`. |
| `pop()` | function | Takes the upper page off. With a page as argument, all above it. With `null`, all but the first. |
| `replace()` | function | Puts another page in place of the upper one. |
| `clear(operation)` | function | Takes all of them away. |
| `find(callback, behavior)` | function | Looks for a page with a function. |
| `get(index, behavior)` | function | The page with a number. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `StackView.index` | int, read-only | The number of a page, from 0. |
| `StackView.status` | choice, read-only | Whether a page is there, coming or going. One of `StackView.Inactive`, `StackView.Deactivating`, `StackView.Activating`, `StackView.Active`. |
| `StackView.view` | StackView | The `StackView` a page is in. |
| `StackView.visible` | bool | Whether a page shows, even below others. |

*Also there:* `popExit`, `pushExit`, `replaceEnter`, `replaceExit`, `popCurrentItem()`, `popToIndex()`, `popToItem()`, `pushItem()`, `pushItems()`, `replaceCurrentItem()`, `StackView.onActivated`, `StackView.onActivating`, `StackView.onDeactivated`, `StackView.onDeactivating`, `StackView.onRemoved`.

```qml
StackView {
    id: stack
    anchors.fill: parent

    initialItem: Page {
        title: "First"
        Button {
            anchors.centerIn: parent
            text: "Next"
            onClicked: stack.push(secondPage)
        }
    }
    Component {
        id: secondPage
        Page {
            title: "Second"
            Button {
                anchors.centerIn: parent
                text: "Back"
                onClicked: stack.pop()
            }
        }
    }
}
```

## SwipeView

Pages beside one another, to swipe through.

`import QtQuick.Controls` · has all that [`Container`](#container) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-swipeview.html)

| Name | Kind | What it is |
|---|---|---|
| `interactive` | bool | Whether they can be swiped. |
| `orientation` | choice | Beside one another or below. One of `Qt.Horizontal`, `Qt.Vertical`. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `SwipeView.index` | int, read-only | The number of a page. |
| `SwipeView.isCurrentItem` | bool, read-only | Whether it's the one that shows. |
| `SwipeView.isNextItem` | bool, read-only | Whether it comes next. |
| `SwipeView.isPreviousItem` | bool, read-only | Whether it was before. |
| `SwipeView.view` | SwipeView | The `SwipeView` a page is in. |

*Also there:* `horizontal`, `vertical`.

```qml
Item {
    anchors.fill: parent

    SwipeView {
        id: swipe
        anchors.fill: parent
        clip: true
        Pane { Label { anchors.centerIn: parent; text: "1" } }
        Pane { Label { anchors.centerIn: parent; text: "2" } }
        Pane { Label { anchors.centerIn: parent; text: "3" } }
    }
    PageIndicator {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        count: swipe.count
        currentIndex: swipe.currentIndex
    }
}
```

## TabBar

A bar of tabs. Tie its `currentIndex` to a `SwipeView` or a `StackLayout`.

`import QtQuick.Controls` · has all that [`Container`](#container) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-tabbar.html)

| Name | Kind | What it is |
|---|---|---|
| `position` | choice | Whether it's at the top or the bottom. Styles draw it accordingly. One of `TabBar.Header`, `TabBar.Footer`. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `TabBar.index` | int, read-only | The number of a tab. |
| `TabBar.tabBar` | TabBar | The bar a tab is in. |

*Also there:* `TabBar.position`.

```qml
Item {
    anchors.fill: parent

    TabBar {
        id: tabs
        width: parent.width
        TabButton { text: "One" }
        TabButton { text: "Two" }
    }
    SwipeView {
        anchors.top: tabs.bottom
        anchors.bottom: parent.bottom
        width: parent.width
        clip: true
        currentIndex: tabs.currentIndex
        onCurrentIndexChanged: tabs.currentIndex = currentIndex

        Pane { Label { text: "The first page" } }
        Pane { Label { text: "The second page" } }
    }
}
```

## TabButton

One tab.

`import QtQuick.Controls` · has all that [`AbstractButton`](controls.md#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-tabbutton.html)

## ToolBar

A bar with a title and buttons.

`import QtQuick.Controls` · has all that [`Pane`](#pane) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-toolbar.html)

| Name | Kind | What it is |
|---|---|---|
| `position` | choice | Whether it's at the top or the bottom. One of `ToolBar.Header`, `ToolBar.Footer`. |

```qml
ToolBar {
    width: parent.width

    RowLayout {
        anchors.fill: parent
        ToolButton { text: "‹" }
        Label {
            text: "Title"
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }
        ToolButton { text: "⋮" }
    }
}
```

## Popup

Something above everything else in the window, that closes when one presses beside it.

`import QtQuick.Controls` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-popup.html)

| Name | Kind | What it is |
|---|---|---|
| `visible` | bool | Whether it's open. |
| `opened` | bool, read-only | Whether it's open and has come to rest. |
| `modal` | bool | Whether nothing else can be used while it's open. |
| `dim` | bool | Whether the rest gets darker. |
| `closePolicy` | choice | What closes it: a press outside, Escape, or only a script. One of `Popup.NoAutoClose`, `Popup.CloseOnPressOutside`, `Popup.CloseOnPressOutsideParent`, `Popup.CloseOnReleaseOutside`, `Popup.CloseOnReleaseOutsideParent`, `Popup.CloseOnEscape`, `Popup.CloseMultiple`. |
| `anchors` | PopupAnchors | Only `anchors.centerIn` works, with its parent or `Overlay.overlay`. |
| `parent` | Item | The item its place is counted from. |
| `margins` | real | How close it may get to the edges of the window. |
| `padding` | real | Room between its edge and the content. |
| `background` | Item | What's behind it. Replace it for another look. |
| `contentItem` | Item | What it shows. |
| `enter` | Transition | How it appears, a `Transition`. |
| `exit` | Transition | How it goes. |
| `focus` | bool | Whether it wants the keyboard when it's open. |
| `popupType` | choice | Whether it's drawn in the window, in one of its own, or by the system. One of `Popup.Item`, `Popup.Window`, `Popup.Native`. |
| `onAboutToShow` | signal | It's about to open. |
| `onAboutToHide` | signal | It's about to close. |
| `onOpened` | signal | It is open. |
| `onClosed` | signal | It is closed. |
| `open()` | function | Opens it. |
| `close()` | function | Closes it. |

*Also there:* `activeFocus`, `availableHeight`, `availableWidth`, `bottomInset`, `bottomMargin`, `bottomPadding`, `clip`, `contentChildren`, `contentData`, `contentHeight`, `contentWidth`, `enabled`, `font`, `height`, `horizontalPadding`, `leftInset`, `leftMargin`, `leftPadding`, `locale`, `mirrored`, `opacity`, `palette`, `rightInset`, `rightMargin`, `rightPadding`, `scale`, `spacing`, `topInset`, `topMargin`, `topPadding`, `transformOrigin`, `verticalPadding`, `width`, `x`, `y`, `z`, `forceActiveFocus()`.

```qml
Button {
    text: "Open"
    onClicked: popup.open()

    Popup {
        id: popup
        y: parent.height + 6
        padding: 16
        Label { text: "Press outside to close" }
    }
}
```

## Dialog

A `Popup` with a title and buttons.

`import QtQuick.Controls` · has all that [`Popup`](#popup) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-dialog.html)

| Name | Kind | What it is |
|---|---|---|
| `title` | string | Its title. |
| `standardButtons` | choice | The buttons: `Dialog.Ok \| Dialog.Cancel`. |
| `header` | Item | Its title bar. |
| `footer` | Item | Its bar of buttons. |
| `result` | int | Whether it was accepted or rejected. |
| `onAccepted` | signal | *OK*, *Yes*, *Save* or the like was pressed. |
| `onRejected` | signal | *Cancel*, *No* or the like was pressed, or Escape. |
| `onApplied` | signal | *Apply* was pressed. |
| `onDiscarded` | signal | *Discard* was pressed. |
| `onAccept` | signal | Closes it as *OK* does. |
| `onReject` | signal | Closes it as *Cancel* does. |
| `done(result)` | function | Closes it with a result. |
| `standardButton(button)` | function | One of its buttons, to change it: `standardButton(Dialog.Ok).enabled = false`. |

*Also there:* `onHelpRequested`, `onReset`.

```qml
Button {
    text: "Ask"
    onClicked: dialog.open()

    Dialog {
        id: dialog
        anchors.centerIn: Overlay.overlay
        modal: true
        title: "Delete it?"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: console.log("deleted")

        Label { text: "This can't be undone." }
    }
}
```

## DialogButtonBox

A bar of buttons in the order the system has them.

`import QtQuick.Controls` · has all that [`Container`](#container) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-dialogbuttonbox.html)

| Name | Kind | What it is |
|---|---|---|
| `standardButtons` | choice | Which ones. |
| `alignment` | choice | Where they are. One of `Qt.AlignLeft`, `Qt.AlignLeading`, `Qt.AlignRight`, `Qt.AlignTrailing`, `Qt.AlignHCenter`, `Qt.AlignJustify`, `Qt.AlignAbsolute`, `Qt.AlignTop`, `Qt.AlignBottom`, `Qt.AlignVCenter`, `Qt.AlignBaseline`, `Qt.AlignCenter`. |
| `onAccepted` | signal | One that agrees was pressed. |
| `onRejected` | signal | One that refuses was pressed. |
| `onClicked` | signal (button) | Any of them was pressed. |
| `onApplied` | signal | *Apply* was pressed. |
| `onDiscarded` | signal | *Discard* was pressed. |
| `onAccept` | signal | Closes it as *OK* does. |
| `onReject` | signal | Closes it as *Cancel* does. |
| `standardButton(button)` | function | One of its buttons, to change it: `standardButton(Dialog.Ok).enabled = false`. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `DialogButtonBox.buttonRole` | choice | What a button of your own means there: `DialogButtonBox.AcceptRole`. |

*Also there:* `buttonLayout`, `defaultButton`, `defaultStandardButton`, `delegate`, `position`, `onHelpRequested`, `onReset`, `DialogButtonBox.buttonBox`.

## Drawer

A panel that slides in from an edge.

`import QtQuick.Controls` · has all that [`Popup`](#popup) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-drawer.html)

| Name | Kind | What it is |
|---|---|---|
| `edge` | choice | From which: `Qt.LeftEdge`, `Qt.BottomEdge`. Also `Qt.TopEdge`, `Qt.RightEdge`. |
| `position` | real | How far it's out, from 0 to 1. |
| `interactive` | bool | Whether it can be pulled out with a finger. |
| `dragMargin` | real | How close to the edge that has to begin. |

```qml
Drawer {
    id: drawer // drawer.open() shows it, or a swipe from the left edge
    width: 260
    height: parent.height

    Column {
        width: parent.width
        ItemDelegate { width: parent.width; text: "Home"; onClicked: drawer.close() }
        ItemDelegate { width: parent.width; text: "Settings"; onClicked: drawer.close() }
    }
}
```

## Menu

A menu. `popup()` opens it at the mouse.

`import QtQuick.Controls` · has all that [`Popup`](#popup) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-menu.html)

| Name | Kind | What it is |
|---|---|---|
| `title` | string | What it's called in a `MenuBar`, or in another menu. |
| `count` | int, read-only | How many entries it has. |
| `currentIndex` | int | Which one is chosen. |
| `cascade` | bool | Whether menus in it open beside it. |
| `popup(parent, x, y, menuItem)` | function | Opens it at the mouse, or at a place. |
| `dismiss()` | function | Closes it, and the ones it's in. |
| `addItem(item)` | function | Adds an entry. |
| `addAction(action)` | function | Adds an entry for an `Action`. |
| `addMenu(menu)` | function | Adds a menu to it. |
| `insertItem(index, item)` | function | Adds an entry at a place. |
| `removeItem(item)` | function | Takes an entry out. |
| `itemAt(index)` | function | The entry with a number. |

*Also there:* `contentData`, `contentModel`, `delegate`, `icon`, `overlap`, `separatorsCollapsible`, `actionAt()`, `insertAction()`, `insertMenu()`, `menuAt()`, `moveItem()`, `removeAction()`, `removeMenu()`, `takeAction()`, `takeItem()`, `takeMenu()`.

```qml
Button {
    text: "Menu"
    onClicked: menu.open()

    Menu {
        id: menu
        MenuItem { text: "Copy"; onTriggered: console.log("copy") }
        MenuItem { text: "Paste"; onTriggered: console.log("paste") }
        MenuSeparator {}
        MenuItem { text: "Delete"; onTriggered: console.log("delete") }
    }
}
```

## MenuItem

An entry in a `Menu`.

`import QtQuick.Controls` · has all that [`AbstractButton`](controls.md#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-menuitem.html)

| Name | Kind | What it is |
|---|---|---|
| `highlighted` | bool | Whether it's the current one. |
| `subMenu` | Menu | The menu it opens. |
| `menu` | Menu | The menu it's in. |
| `onTriggered` | signal | It was chosen. |

*Also there:* `arrow`, `textPadding`.

## MenuSeparator

A line between entries.

`import QtQuick.Controls` · has all that [`Control`](controls.md#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-menuseparator.html)

## MenuBar

A bar of menus. On a Mac it's the one at the top of the screen.

`import QtQuick.Controls` · has all that [`Container`](#container) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-menubar.html)

| Name | Kind | What it is |
|---|---|---|
| `menus` | list of Menu | The menus in it. |
| `addMenu(menu)` | function | Adds one. |

*Also there:* `contentData`, `delegate`, `insertMenu()`, `menuAt()`, `removeMenu()`, `takeMenu()`.

## MenuBarItem

One title in a `MenuBar`.

`import QtQuick.Controls` · has all that [`AbstractButton`](controls.md#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-menubaritem.html)

| Name | Kind | What it is |
|---|---|---|
| `menu` | Menu | The menu it opens. |
| `onTriggered` | signal | It was chosen. |

*Also there:* `highlighted`, `menuBar`.

## ContextMenu

A menu that opens with the right mouse button, or by holding.

`import QtQuick.Controls` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-contextmenu.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `ContextMenu.menu` | Menu | Which one: `ContextMenu.menu: Menu { … }`. |
| `ContextMenu.onRequested` | signal (position) | Someone wants it, at this place. |

## ToolTip

A hint. Usually written on another control: `ToolTip.text: "…"; ToolTip.visible: hovered`.

`import QtQuick.Controls` · has all that [`Popup`](#popup) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-tooltip.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What it says. |
| `delay` | int | After how many milliseconds it comes. |
| `timeout` | int | After how many it goes. |
| `show(text, ms)` | function | Shows it with a text. |
| `hide()` | function | Hides it. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `ToolTip.text` | string | What it says. |
| `ToolTip.visible` | bool | Whether it's shown. |
| `ToolTip.delay` | int | After how many milliseconds it comes. |
| `ToolTip.timeout` | int | After how many it goes. |

*Also there:* `ToolTip.policy`, `ToolTip.toolTip`, `ToolTip.hide()`, `ToolTip.show()`.

```qml
Button {
    text: "What is this?"
    hoverEnabled: true
    ToolTip.visible: hovered
    ToolTip.delay: 500
    ToolTip.text: "A short explanation"
}
```

## Overlay

The layer all popups are in.

`import QtQuick.Controls` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-overlay.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `Overlay.overlay` | Overlay | The layer itself: `anchors.centerIn: Overlay.overlay`. |
| `Overlay.modal` | Component | What darkens the rest behind a modal popup. |
| `Overlay.modeless` | Component | The same for one that isn't modal. |

*Also there:* `modal`, `modeless`, `onPressed`, `onReleased`, `Overlay.onPressed`, `Overlay.onReleased`.

## FileDialog

The system's window for choosing a file. In `QtQuick.Dialogs`.

`import QtQuick.Dialogs` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-dialogs-filedialog.html)

| Name | Kind | What it is |
|---|---|---|
| `title` | string | What its title bar says. |
| `visible` | bool | Whether it's open. |
| `result` | int | Whether something was chosen. |
| `fileMode` | choice | One file, several, or a name to save as. One of `FileDialog.OpenFile`, `FileDialog.OpenFiles`, `FileDialog.SaveFile`. |
| `nameFilters` | list of string | The kinds of files: `["Pictures (*.png *.jpg)"]`. |
| `currentFolder` | url | Where it begins. |
| `selectedFile` | url | What was chosen. |
| `selectedFiles` | list of url | If it was several. |
| `defaultSuffix` | string | Added to a name without one. |
| `acceptLabel` | string | What its button says. |
| `onAccepted` | signal | Something was chosen. |
| `onRejected` | signal | It was closed without. |
| `open()` | function | Opens it. |
| `close()` | function | Closes it. |

*Also there:* `currentFile`, `currentFiles`, `options`, `rejectLabel`, `selectedNameFilter`, `modality`, `parentWindow`, `popupType`, `accept()`, `done()`, `reject()`.

```qml
Button {
    text: "Choose a file"
    onClicked: fileDialog.open()

    FileDialog {
        id: fileDialog
        nameFilters: ["Pictures (*.png *.jpg)", "All files (*)"]
        onAccepted: console.log(selectedFile)
    }
}
```

## FolderDialog

The same for a folder.

`import QtQuick.Dialogs` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-dialogs-folderdialog.html)

| Name | Kind | What it is |
|---|---|---|
| `currentFolder` | url | Where it begins. |
| `selectedFolder` | url | What was chosen. |
| `title` | string | What its title bar says. |
| `visible` | bool | Whether it's open. |
| `result` | int | Whether something was chosen. |
| `acceptLabel` | string | What its button says. |
| `onAccepted` | signal | Something was chosen. |
| `onRejected` | signal | It was closed without. |
| `open()` | function | Opens it. |
| `close()` | function | Closes it. |

*Also there:* `options`, `rejectLabel`, `modality`, `parentWindow`, `popupType`, `accept()`, `done()`, `reject()`.

## ColorDialog

The system's window for choosing a color.

`import QtQuick.Dialogs` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-dialogs-colordialog.html)

| Name | Kind | What it is |
|---|---|---|
| `selectedColor` | color | The color. |
| `options` | choice | Whether it has transparency: `ColorDialog.ShowAlphaChannel`. Also `ColorDialog.NoButtons`, `ColorDialog.DontUseNativeDialog`, `ColorDialog.NoEyeDropperButton`. |
| `title` | string | What its title bar says. |
| `visible` | bool | Whether it's open. |
| `result` | int | Whether something was chosen. |
| `onAccepted` | signal | Something was chosen. |
| `onRejected` | signal | It was closed without. |
| `open()` | function | Opens it. |
| `close()` | function | Closes it. |

*Also there:* `modality`, `parentWindow`, `popupType`, `accept()`, `done()`, `reject()`.

```qml
Button {
    text: "Choose a color"
    onClicked: colorDialog.open()

    ColorDialog {
        id: colorDialog
        selectedColor: "#4fb8d8"
        onAccepted: console.log(selectedColor)
    }
}
```

## FontDialog

The system's window for choosing a font.

`import QtQuick.Dialogs` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-dialogs-fontdialog.html)

| Name | Kind | What it is |
|---|---|---|
| `currentFont` | font | The one it begins with. |
| `selectedFont` | font | What was chosen. |
| `title` | string | What its title bar says. |
| `visible` | bool | Whether it's open. |
| `result` | int | Whether something was chosen. |
| `onAccepted` | signal | Something was chosen. |
| `onRejected` | signal | It was closed without. |
| `open()` | function | Opens it. |
| `close()` | function | Closes it. |

*Also there:* `options`, `modality`, `parentWindow`, `popupType`, `accept()`, `done()`, `reject()`.

## MessageDialog

The system's window for a message or a question.

`import QtQuick.Dialogs` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-dialogs-messagedialog.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What it says. |
| `informativeText` | string | More, in small print. |
| `detailedText` | string | Even more, when asked for. |
| `buttons` | choice | The buttons: `MessageDialog.Yes \| MessageDialog.No`. |
| `title` | string | What its title bar says. |
| `visible` | bool | Whether it's open. |
| `result` | int | Whether something was chosen. |
| `onButtonClicked` | signal (button, role) | One was pressed. |
| `onAccepted` | signal | Something was chosen. |
| `onRejected` | signal | It was closed without. |
| `open()` | function | Opens it. |
| `close()` | function | Closes it. |

*Also there:* `onAccept`, `onReject`, `modality`, `parentWindow`, `popupType`, `accept()`, `done()`, `reject()`.
