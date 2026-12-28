<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Buttons and fields

The controls for doing something, choosing and writing. They are in `QtQuick.Controls`. How they look depends on the [style](javascript.md#styles-of-the-controls).

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[Control](#control) · [AbstractButton](#abstractbutton) · [Button](#button) · [RoundButton](#roundbutton) · [ToolButton](#toolbutton) · [DelayButton](#delaybutton) · [CheckBox](#checkbox) · [RadioButton](#radiobutton) · [Switch](#switch) · [ButtonGroup](#buttongroup) · [Action](#action) · [ActionGroup](#actiongroup) · [TextField](#textfield) · [TextArea](#textarea) · [SearchField](#searchfield) · [ComboBox](#combobox) · [Slider](#slider) · [RangeSlider](#rangeslider) · [SpinBox](#spinbox) · [DoubleSpinBox](#doublespinbox) · [Dial](#dial) · [Tumbler](#tumbler) · [MonthGrid](#monthgrid) · [DayOfWeekRow](#dayofweekrow) · [WeekNumberColumn](#weeknumbercolumn) · [CalendarModel](#calendarmodel) · [Label](#label) · [ProgressBar](#progressbar) · [BusyIndicator](#busyindicator) · [PageIndicator](#pageindicator) · [ToolSeparator](#toolseparator)

## Control

The base of the controls. Any of them has a `background` and a `contentItem` that you can replace.

`import QtQuick.Controls` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-control.html)

| Name | Kind | What it is |
|---|---|---|
| `background` | Item | What is drawn behind it. Replace it for another look. |
| `contentItem` | Item | What it shows, such as its text. |
| `padding` | real | Room between its edge and the content. `leftPadding`, `horizontalPadding` and so on for single sides. |
| `topInset` | real | Room between its edge and the background. So with the other sides. |
| `spacing` | real | Room between its parts, such as a check mark and its text. |
| `availableWidth` | real, read-only | The width without the padding. |
| `availableHeight` | real, read-only | The height without the padding. |
| `font` | font | The font in it, and in the controls inside it. |
| `hovered` | bool, read-only | Whether the mouse is over it. |
| `hoverEnabled` | bool | Whether it cares. |
| `visualFocus` | bool, read-only | Whether it has the keyboard because of the Tab key, and should show that. |
| `focusReason` | choice | Why it has the keyboard. One of `Qt.MouseFocusReason`, `Qt.TabFocusReason`, `Qt.BacktabFocusReason`, `Qt.ActiveWindowFocusReason`, `Qt.PopupFocusReason`, `Qt.ShortcutFocusReason`, `Qt.MenuBarFocusReason`, `Qt.OtherFocusReason`, `Qt.NoFocusReason`. |
| `wheelEnabled` | bool | Whether it reacts to the wheel. |
| `locale` | Locale | How it writes numbers and dates. |
| `mirrored` | bool, read-only | Whether it's laid out from right to left. |

*Also there:* `baselineOffset`, `bottomInset`, `bottomPadding`, `focusPolicy`, `horizontalPadding`, `leftInset`, `leftPadding`, `rightInset`, `rightPadding`, `topPadding`, `verticalPadding`.

## AbstractButton

What all buttons have in common, check boxes and list rows included.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-abstractbutton.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What it says. |
| `icon` | Icon | A picture beside the text: `icon.source`, `icon.color`, `icon.width`. |
| `display` | choice | Whether the icon, the text or both show. One of `AbstractButton.IconOnly`, `AbstractButton.TextOnly`, `AbstractButton.TextBesideIcon`, `AbstractButton.TextUnderIcon`. |
| `action` | Action | An `Action` that says what it does, and that others can share. |
| `checkable` | bool | Whether it stays down until it's pressed again. |
| `checked` | bool | Whether it's down, or has its check mark. |
| `down` | bool | Whether it looks pressed. |
| `pressed` | bool, read-only | Whether a finger or the mouse is on it. |
| `autoExclusive` | bool | Whether only one of its siblings can be checked. |
| `autoRepeat` | bool | Whether it clicks again and again while it's held. |
| `autoRepeatDelay` | int | After how many milliseconds that begins. |
| `autoRepeatInterval` | int | And how often then. |
| `indicator` | Item | The box, the circle or the switch. Replace it for another look. |
| `onClicked` | signal | It was pressed and let go. |
| `onPressAndHold` | signal | It's been held for a while. |
| `onDoubleClicked` | signal | It was pressed twice. |
| `onToggled` | signal | Someone has checked or unchecked it, not a script. |
| `click()` | function | Does what a click does. |
| `toggle()` | function | Checks or unchecks it. |

*Also there:* `pressX`, `pressY`, `onCanceled`, `onReleased`, `animateClick()`.

## Button

Something to press.

`import QtQuick.Controls` · has all that [`AbstractButton`](#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-button.html)

| Name | Kind | What it is |
|---|---|---|
| `highlighted` | bool | Whether it's the one that matters most. |
| `flat` | bool | Whether it has no background until it's touched. |

```qml
Button {
    text: "Press me"
    onClicked: console.log("pressed")
}
```

## RoundButton

A round one.

`import QtQuick.Controls` · has all that [`Button`](#button) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-roundbutton.html)

| Name | Kind | What it is |
|---|---|---|
| `radius` | real | How round. |

```qml
RoundButton {
    anchors.right: parent.right
    anchors.bottom: parent.bottom
    anchors.margins: 16
    width: 56
    height: 56
    text: "+"
    font.pixelSize: 24
    highlighted: true
    onClicked: console.log("add")
}
```

## ToolButton

A small one for a `ToolBar`.

`import QtQuick.Controls` · has all that [`Button`](#button) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-toolbutton.html)

```qml
ToolButton {
    text: "⋮"
    onClicked: console.log("more")
}
```

## DelayButton

Has to be held down before it does something.

`import QtQuick.Controls` · has all that [`AbstractButton`](#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-delaybutton.html)

| Name | Kind | What it is |
|---|---|---|
| `delay` | int | For how many milliseconds. |
| `progress` | real | How far it is, from 0 to 1. |
| `onActivated` | signal | It was held long enough. |

*Also there:* `transition`.

```qml
DelayButton {
    text: "Hold to delete"
    delay: 1500
    onActivated: console.log("deleted")
}
```

## CheckBox

Yes or no. Several of them are independent.

`import QtQuick.Controls` · has all that [`AbstractButton`](#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-checkbox.html)

| Name | Kind | What it is |
|---|---|---|
| `checkState` | choice | Unchecked, checked, or in between: `Qt.PartiallyChecked`. Also `Qt.Unchecked`, `Qt.Checked`. |
| `tristate` | bool | Whether there is an in between. |
| `nextCheckState` | var | A function that says what comes next. |

```qml
CheckBox {
    text: "Remember me"
    checked: true
    onToggled: console.log(checked)
}
```

## RadioButton

One of a few. Those with the same parent belong together.

`import QtQuick.Controls` · has all that [`AbstractButton`](#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-radiobutton.html)

```qml
Column {
    ButtonGroup { id: sizes }

    RadioButton { text: "Small"; ButtonGroup.group: sizes }
    RadioButton { text: "Medium"; ButtonGroup.group: sizes; checked: true }
    RadioButton { text: "Large"; ButtonGroup.group: sizes }
}
```

## Switch

On or off, with an effect at once.

`import QtQuick.Controls` · has all that [`AbstractButton`](#abstractbutton) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-switch.html)

| Name | Kind | What it is |
|---|---|---|
| `position` | real | Where its knob is, from 0 to 1. |

*Also there:* `visualPosition`.

```qml
Switch {
    text: "Wi-Fi"
    checked: true
    onToggled: console.log(checked)
}
```

## ButtonGroup

Buttons of which one can be checked, wherever they are.

`import QtQuick.Controls` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-buttongroup.html)

| Name | Kind | What it is |
|---|---|---|
| `buttons` | list of AbstractButton | The ones in it: `buttons: column.children`. |
| `checkedButton` | AbstractButton | The one that's checked. |
| `exclusive` | bool | Whether only one can be. |
| `checkState` | choice | All of them, some or none. For a check box above others. One of `Qt.Unchecked`, `Qt.PartiallyChecked`, `Qt.Checked`. |
| `onClicked` | signal (button) | One of them was clicked. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `ButtonGroup.group` | ButtonGroup | The group a button belongs to: `ButtonGroup.group: sizes`. |

*Also there:* `addButton()`, `removeButton()`.

## Action

Something one can do, with a name and a key. A menu, a button and a key can share it.

`import QtQuick.Controls` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-action.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What it's called. |
| `icon` | Icon | Its picture. |
| `shortcut` | var | Its key: `"Ctrl+S"` or `StandardKey.Save`. |
| `enabled` | bool | Whether it can be done now. All that use it follow. |
| `checkable` | bool | Whether it can be on or off. |
| `checked` | bool | Whether it's on. |
| `onTriggered` | signal | Do it. |
| `onToggled` | signal | It was switched on or off. |
| `trigger(source)` | function | Does it. |

*Also there:* `toggle()`.

## ActionGroup

Actions of which one can be on.

`import QtQuick.Controls` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-actiongroup.html)

| Name | Kind | What it is |
|---|---|---|
| `actions` | list of Action | The ones in it. |
| `checkedAction` | Action | The one that's on. |
| `exclusive` | bool | Whether only one can be. |
| `onTriggered` | signal (action) | One of them was used. |

*Also there:* `enabled`, `addAction()`, `removeAction()`.

## TextField

One line to write in, with a frame. It has everything that [`TextInput`](text.md#textinput) has.

`import QtQuick.Controls` · has all that [`TextInput`](text.md#textinput) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-textfield.html)

| Name | Kind | What it is |
|---|---|---|
| `placeholderText` | string | The hint while it's empty. |
| `placeholderTextColor` | color | Its color. |
| `background` | Item | The frame. Replace it for another look. |
| `onPressAndHold` | signal (event) | It was held for a while. |

*Also there:* `bottomInset`, `focusReason`, `font`, `hoverEnabled`, `hovered`, `leftInset`, `rightInset`, `topInset`, `onPressed`, `onReleased`.

```qml
TextField {
    width: 240
    placeholderText: "Your name"
    onAccepted: console.log(text)
}
```

## TextArea

Several lines to write in. It has everything that [`TextEdit`](text.md#textedit) has. Put it into a `ScrollView`.

`import QtQuick.Controls` · has all that [`TextEdit`](text.md#textedit) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-textarea.html)

| Name | Kind | What it is |
|---|---|---|
| `placeholderText` | string | The hint while it's empty. |
| `placeholderTextColor` | color | Its color. |
| `background` | Item | The frame. Replace it for another look. |
| `onPressAndHold` | signal (event) | It was held for a while. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `TextArea.flickable` | TextArea | Ties it to a `Flickable`: `TextArea.flickable: TextArea { … }`. |

*Also there:* `bottomInset`, `focusReason`, `font`, `hoverEnabled`, `hovered`, `leftInset`, `rightInset`, `topInset`, `onPressed`, `onReleased`.

```qml
ScrollView {
    width: 280
    height: 120

    TextArea {
        placeholderText: "Write something"
        wrapMode: TextArea.Wrap
    }
}
```

## SearchField

A field to search, with a magnifying glass and a cross.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-searchfield.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What is searched for. |
| `placeholderText` | string | The hint while it's empty. |
| `suggestionModel` | var | What to suggest while someone writes. |
| `textRole` | string | Which part of a suggestion is its text. |
| `live` | bool | Whether it searches with each letter. |
| `onSearchTriggered` | signal | Search for this now. |
| `onTextEdited` | signal | Someone wrote. |
| `onClearButtonPressed` | signal | The cross was pressed. |

*Also there:* `clearIndicator`, `currentIndex`, `cursorPosition`, `delegate`, `delegateModel`, `highlightedIndex`, `popup`, `searchIndicator`, `selectTextByMouse`, `selectedText`, `selectionEnd`, `selectionStart`, `suggestionCount`, `onAccepted`, `onActivated`, `onHighlighted`, `onSearchButtonPressed`, `deselect()`, `select()`, `selectAll()`, `selectWord()`.

```qml
SearchField {
    width: 240
    onTextChanged: console.log(text)
}
```

## ComboBox

One of many, from a list that opens.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-combobox.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | var | What there is to choose from: a list of texts, a `ListModel`, a number. |
| `currentIndex` | int | The number of the chosen one, from 0. -1 for none. |
| `currentText` | string, read-only | Its text. |
| `currentValue` | var | Its value, by `valueRole`. |
| `textRole` | string | Which part of an entry is shown. |
| `valueRole` | string | Which part of an entry is its value. |
| `displayText` | string | What it says. Usually `currentText`. |
| `editable` | bool | Whether one can write something else. |
| `editText` | string | What was written. |
| `count` | int, read-only | How many there are. |
| `delegate` | Component | What a row in the list looks like. |
| `popup` | Popup | The list that opens. |
| `implicitContentWidthPolicy` | choice | Whether it makes itself as wide as its longest entry. One of `ComboBox.ContentItemImplicitWidth`, `ComboBox.WidestText`, `ComboBox.WidestTextWhenCompleted`. |
| `onActivated` | signal (index) | Someone chose one. |
| `onAccepted` | signal | Something was written, and Return pressed. |
| `find(text, flags)` | function | The number of a text, or -1. |
| `indexOfValue(value)` | function | The number of a value, or -1. |
| `textAt(index)` | function | The text with a number. |
| `valueAt(index)` | function | The value with a number. |

*Also there:* `acceptableInput`, `delegateModel`, `down`, `flat`, `highlightOnHover`, `highlightedIndex`, `indicator`, `inputMethodComposing`, `inputMethodHints`, `pressed`, `selectTextByMouse`, `validator`, `onHighlighted`, `decrementCurrentIndex()`, `incrementCurrentIndex()`, `selectAll()`.

```qml
ComboBox {
    width: 200
    model: ["Apple", "Banana", "Cherry"]
    onActivated: console.log(currentText)
}
```

## Slider

A value in a range.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-slider.html)

| Name | Kind | What it is |
|---|---|---|
| `from` | real | Where it begins. |
| `to` | real | Where it ends. |
| `value` | real | Where it is. |
| `stepSize` | real | Only multiples of this, together with `snapMode`. |
| `snapMode` | choice | Whether it jumps from step to step. One of `Slider.NoSnap`, `Slider.SnapAlways`, `Slider.SnapOnRelease`. |
| `live` | bool | Whether `value` follows the finger, or changes when it's let go. |
| `position` | real, read-only | The same from 0 to 1. |
| `visualPosition` | real, read-only | The same for drawing, when it goes from right to left. |
| `orientation` | choice | Lying or standing. One of `Qt.Horizontal`, `Qt.Vertical`. |
| `pressed` | bool | Whether someone is moving it. |
| `handle` | Item | The knob. Replace it for another look. |
| `onMoved` | signal | Someone has moved it. |
| `increase()` | function | One step more. |
| `decrease()` | function | One step less. |

*Also there:* `horizontal`, `touchDragThreshold`, `vertical`, `valueAt()`.

```qml
Slider {
    width: 240
    from: 0
    to: 100
    value: 40
    onMoved: console.log(Math.round(value))
}
```

## RangeSlider

From one value to another.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-rangeslider.html)

| Name | Kind | What it is |
|---|---|---|
| `first` | RangeSliderNode | The lower knob: `first.value`, `first.position`, `first.handle`. |
| `second` | RangeSliderNode | The upper one. |
| `from` | real | Where it begins. |
| `to` | real | Where it ends. |
| `stepSize` | real | Only multiples of this. |
| `snapMode` | choice | Whether it jumps from step to step. One of `RangeSlider.NoSnap`, `RangeSlider.SnapAlways`, `RangeSlider.SnapOnRelease`. |
| `live` | bool | Whether the values follow the finger. |
| `orientation` | choice | Lying or standing. One of `Qt.Horizontal`, `Qt.Vertical`. |
| `setValues(firstValue, secondValue)` | function | Sets both at once. |

*Also there:* `crossingEnabled`, `horizontal`, `touchDragThreshold`, `vertical`, `valueAt()`.

```qml
RangeSlider {
    width: 240
    from: 0
    to: 100
    first.value: 25
    second.value: 75
}
```

## SpinBox

A whole number with plus and minus.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-spinbox.html)

| Name | Kind | What it is |
|---|---|---|
| `value` | int | The number. |
| `from` | int | The least. 0, if you don't say. |
| `to` | int | The most. 99, if you don't say. |
| `stepSize` | int | How much a press adds. |
| `editable` | bool | Whether it can be written. |
| `wrap` | bool | Whether it goes on at the other end. |
| `textFromValue` | var | A function that makes the text, for units or names. |
| `valueFromText` | var | The way back. |
| `displayText` | string, read-only | What it says. |
| `onValueModified` | signal | Someone changed it. |
| `increase()` | function | One step more. |
| `decrease()` | function | One step less. |

*Also there:* `down`, `inputMethodComposing`, `inputMethodHints`, `live`, `up`, `validator`.

```qml
SpinBox {
    from: 0
    to: 10
    value: 1
    editable: true
}
```

## DoubleSpinBox

The same with places after the point.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-doublespinbox.html)

| Name | Kind | What it is |
|---|---|---|
| `value` | real | The number. |
| `from` | real | The least. |
| `to` | real | The most. |
| `decimals` | int | How many places after the point. |
| `stepSize` | real | How much a press adds. |
| `editable` | bool | Whether it can be written. |
| `wrap` | bool | Whether it goes on at the other end. |
| `textFromValue` | var | A function that makes the text, for units or names. |
| `valueFromText` | var | The way back. |
| `displayText` | string, read-only | What it says. |
| `onValueModified` | signal | Someone changed it. |
| `increase()` | function | One step more. |
| `decrease()` | function | One step less. |

*Also there:* `down`, `inputMethodComposing`, `inputMethodHints`, `up`, `validator`.

## Dial

A knob to turn.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-dial.html)

| Name | Kind | What it is |
|---|---|---|
| `value` | real | Where it is. |
| `from` | real | Where it begins. |
| `to` | real | Where it ends. |
| `stepSize` | real | Only multiples of this. |
| `snapMode` | choice | Whether it jumps from step to step. One of `Dial.NoSnap`, `Dial.SnapAlways`, `Dial.SnapOnRelease`. |
| `startAngle` | real | At which angle it begins. |
| `endAngle` | real | At which angle it ends. |
| `angle` | real, read-only | The angle it's at. |
| `position` | real, read-only | The same from 0 to 1. |
| `wrap` | bool | Whether it can be turned over the end. |
| `inputMode` | choice | Whether it's turned in circles or pushed up and down. One of `Dial.Circular`, `Dial.Horizontal`, `Dial.Vertical`. |
| `live` | bool | Whether `value` follows the finger, or changes when it's let go. |
| `pressed` | bool, read-only | Whether someone is moving it. |
| `handle` | Item | The knob. Replace it for another look. |
| `onMoved` | signal | Someone has turned it. |
| `increase()` | function | One step more. |
| `decrease()` | function | One step less. |

*Also there:* `onWrapped`.

```qml
Dial {
    from: 0
    to: 100
    value: 40
}
```

## Tumbler

A wheel to spin, as for times.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-tumbler.html)

| Name | Kind | What it is |
|---|---|---|
| `model` | var | What's on it. |
| `currentIndex` | int | Which one is in the middle. |
| `visibleItemCount` | int | How many can be seen. |
| `wrap` | bool | Whether it goes round and round. |
| `delegate` | Component | What an entry looks like. |
| `moving` | bool, read-only | Whether it's spinning. |

**For other objects:** what is written in them, or asked there.

| Name | Kind | What it is |
|---|---|---|
| `Tumbler.displacement` | real, read-only | How far an entry is from the middle. To fade it. |

*Also there:* `count`, `currentItem`, `flickDeceleration`, `positionViewAtIndex()`, `Tumbler.tumbler`.

```qml
Tumbler {
    model: 24
    currentIndex: 8
    visibleItemCount: 5
}
```

## MonthGrid

The days of a month.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-monthgrid.html)

| Name | Kind | What it is |
|---|---|---|
| `month` | int | Which one, from 0 for January. |
| `year` | int | Of which year. |
| `delegate` | Component | What a day looks like. It gets `model.day`, `model.date`, `model.today`. |
| `onClicked` | signal (date) | A day was pressed. |

*Also there:* `source`, `title`, `onPressAndHold`, `onPressed`, `onReleased`.

```qml
Column {
    width: 280

    DayOfWeekRow { width: parent.width }
    MonthGrid {
        id: month
        width: parent.width
        month: new Date().getMonth()
        year: new Date().getFullYear()
        onClicked: date => console.log(date)
    }
}
```

## DayOfWeekRow

The names of the days above a `MonthGrid`.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-dayofweekrow.html)

| Name | Kind | What it is |
|---|---|---|
| `delegate` | Component | What a name looks like. |

*Also there:* `source`.

## WeekNumberColumn

The numbers of the weeks beside a `MonthGrid`.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-weeknumbercolumn.html)

| Name | Kind | What it is |
|---|---|---|
| `month` | int | Of which month. |
| `year` | int | Of which year. |

*Also there:* `delegate`, `source`.

## CalendarModel

Months, one after the other, for a list of `MonthGrid`s.

`import QtQuick.Controls` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-calendarmodel.html)

| Name | Kind | What it is |
|---|---|---|
| `from` | date | The first date. |
| `to` | date | The last date. |
| `monthAt(index)` | function | The month with a number. |
| `yearAt(index)` | function | The year of it. |
| `indexOf(year, month)` | function | The number for a date. |

*Also there:* `count`.

## Label

Text in the font and the color of the app. It has everything that [`Text`](text.md#text) has.

`import QtQuick.Controls` · has all that [`Text`](text.md#text) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-label.html)

| Name | Kind | What it is |
|---|---|---|
| `background` | Item | Something behind the text. |

*Also there:* `bottomInset`, `font`, `leftInset`, `rightInset`, `topInset`.

```qml
Label {
    text: "A label"
    font.pixelSize: 18
}
```

## ProgressBar

How far it is.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-progressbar.html)

| Name | Kind | What it is |
|---|---|---|
| `value` | real | How far. |
| `from` | real | Where it begins. 0, if you don't say. |
| `to` | real | Where it ends. 1, if you don't say. |
| `indeterminate` | bool | Whether one can't know, and it only moves. |
| `position` | real, read-only | The same from 0 to 1. |

*Also there:* `visualPosition`.

```qml
ProgressBar {
    width: 240
    value: 0.6
}
```

## BusyIndicator

It takes a while.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-busyindicator.html)

| Name | Kind | What it is |
|---|---|---|
| `running` | bool | Whether it turns. |

```qml
BusyIndicator {
    running: true
}
```

## PageIndicator

A dot for each page.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-pageindicator.html)

| Name | Kind | What it is |
|---|---|---|
| `count` | int | How many. |
| `currentIndex` | int | Which one is lit. |
| `interactive` | bool | Whether they can be pressed. |
| `delegate` | Component | What a dot looks like. |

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

## ToolSeparator

A line between things in a `ToolBar`.

`import QtQuick.Controls` · has all that [`Control`](#control) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-controls-toolseparator.html)

| Name | Kind | What it is |
|---|---|---|
| `orientation` | choice | Lying or standing. One of `Qt.Horizontal`, `Qt.Vertical`. |

*Also there:* `horizontal`, `vertical`.
