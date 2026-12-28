<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Text and fonts

Showing text and writing it, without the frame of a control. Fields with a frame are among the [controls](controls.md).

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[Text](#text) · [TextInput](#textinput) · [TextEdit](#textedit) · [FontLoader](#fontloader) · [FontMetrics](#fontmetrics) · [TextMetrics](#textmetrics) · [FontInfo](#fontinfo) · [IntValidator](#intvalidator) · [DoubleValidator](#doublevalidator) · [RegularExpressionValidator](#regularexpressionvalidator) · [TextDocument](#textdocument) · [TextSelection](#textselection)

## Text

Text in any font, size and color. For text in the colors of the app, see [`Label`](controls.md#label).

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-text.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What it says. |
| `color` | color | Its color. |
| `font` | font | Its font: `font.pixelSize`, `font.bold`, `font.family`, `font.weight`, `font.italic`, `font.letterSpacing`. |
| `wrapMode` | choice | Where a line may end. `Text.Wrap` breaks between words, or in one if it's too long. Needs a `width`. Also `Text.NoWrap`, `Text.WordWrap`, `Text.WrapAnywhere`, `Text.WrapAtWordBoundaryOrAnywhere`. |
| `elide` | choice | Puts … where the text is cut because the width isn't enough. One of `Text.ElideLeft`, `Text.ElideRight`, `Text.ElideMiddle`, `Text.ElideNone`. |
| `horizontalAlignment` | choice | Left, right, centered or justified. Needs a `width`. One of `Text.AlignLeft`, `Text.AlignRight`, `Text.AlignHCenter`, `Text.AlignJustify`. |
| `verticalAlignment` | choice | Top, middle or bottom. Needs a `height`. One of `Text.AlignTop`, `Text.AlignBottom`, `Text.AlignVCenter`. |
| `maximumLineCount` | int | The most lines it shows. With `elide` the last one ends in …. |
| `lineHeight` | real | The distance of lines, as a factor: 1.3. |
| `lineHeightMode` | choice | Whether `lineHeight` is a factor or in pixels. One of `Text.ProportionalHeight`, `Text.FixedHeight`. |
| `textFormat` | choice | How it's read: as it is, or with tags such as `<b>`, or Markdown. One of `Text.PlainText`, `Text.RichText`, `Text.MarkdownText`, `Text.AutoText`, `Text.StyledText`. |
| `truncated` | bool, read-only | Whether some of it doesn't show. |
| `lineCount` | int, read-only | How many lines it has. |
| `contentWidth` | real, read-only | How wide the text is, whatever the width of the item. |
| `contentHeight` | real, read-only | How high the text is. |
| `padding` | real | Room around the text. `leftPadding` and so on for one side. |
| `fontSizeMode` | choice | Makes the text smaller until it fits: `Text.Fit`. `font.pixelSize` is then the most. Also `Text.FixedSize`, `Text.HorizontalFit`, `Text.VerticalFit`. |
| `minimumPixelSize` | int | The least, for `fontSizeMode`. |
| `style` | choice | Raised, sunken, or with an outline. One of `Text.Normal`, `Text.Outline`, `Text.Raised`, `Text.Sunken`. |
| `styleColor` | color | The color of that. |
| `linkColor` | color | The color of links. |
| `hoveredLink` | string, read-only | The link the mouse is over. |
| `renderType` | choice | Who draws the letters: Qt, the system, or as curves, which stay sharp when they are scaled. One of `Text.QtRendering`, `Text.NativeRendering`, `Text.CurveRendering`. |
| `baseUrl` | url | Where pictures and links in it are looked for. |
| `advance` | size, read-only | Where the next text would begin, to put one after the other. |
| `onLinkActivated` | signal (link) | A link was pressed. |
| `onLinkHovered` | signal (link) | The mouse has gone onto a link, or off it. |
| `linkAt(x, y)` | function | The link at a point, or an empty text. |
| `forceLayout()` | function | Lays it out now instead of a moment later. |

*Also there:* `bottomPadding`, `fontInfo`, `leftPadding`, `minimumPointSize`, `paintedHeight`, `paintedWidth`, `renderTypeQuality`, `rightPadding`, `topPadding`, `onLineLaidOut`.

```qml
Text {
    text: "Hello"
    color: "#4fb8d8"
    font.pixelSize: 32
    font.bold: true
}
```

## TextInput

One line to write in, without a frame. [`TextField`](controls.md#textfield) is one with it.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-textinput.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What is written. |
| `displayText` | string, read-only | What is shown, for example dots. |
| `echoMode` | choice | Whether it's shown as it is, as dots, or not at all: `TextInput.Password`. Also `TextInput.Normal`, `TextInput.NoEcho`, `TextInput.PasswordEchoOnEdit`. |
| `validator` | Validator | What may be written: an `IntValidator`, `DoubleValidator` or `RegularExpressionValidator`. |
| `inputMask` | string | A pattern for each place: `"00.00.0000"`. |
| `acceptableInput` | bool, read-only | Whether it fits the validator and the mask. |
| `maximumLength` | int | How many letters at most. |
| `inputMethodHints` | choice | What an on-screen keyboard should look like: `Qt.ImhDigitsOnly`, `Qt.ImhEmailCharactersOnly`, `Qt.ImhNoPredictiveText`. |
| `readOnly` | bool | Whether it can only be read and copied. |
| `cursorPosition` | int | Where the cursor is. |
| `cursorVisible` | bool | Whether the cursor is shown. |
| `cursorDelegate` | Component | What the cursor looks like. |
| `selectedText` | string, read-only | What is selected. |
| `selectionStart` | int, read-only | Where the selection begins. |
| `selectionEnd` | int, read-only | Where the selection ends. |
| `selectByMouse` | bool | Whether the mouse selects. |
| `selectionColor` | color | The background of what is selected. |
| `selectedTextColor` | color | The text of what is selected. |
| `preeditText` | string, read-only | What an on-screen keyboard is still composing. It isn't in `text` yet. |
| `canUndo` | bool, read-only | Whether there's something to undo. |
| `canRedo` | bool, read-only | Whether there's something to redo. |
| `canPaste` | bool, read-only | Whether the clipboard has something for it. |
| `color` | color | Its color. |
| `font` | font | Its font: `font.pixelSize`, `font.bold`, `font.family`, `font.weight`, `font.italic`, `font.letterSpacing`. |
| `wrapMode` | choice | Where a line may end. `Text.Wrap` breaks between words, or in one if it's too long. Needs a `width`. One of `TextInput.NoWrap`, `TextInput.WordWrap`, `TextInput.WrapAnywhere`, `TextInput.WrapAtWordBoundaryOrAnywhere`, `TextInput.Wrap`. |
| `horizontalAlignment` | choice | Left, right, centered or justified. Needs a `width`. One of `TextInput.AlignLeft`, `TextInput.AlignRight`, `TextInput.AlignHCenter`. |
| `verticalAlignment` | choice | Top, middle or bottom. Needs a `height`. One of `TextInput.AlignTop`, `TextInput.AlignBottom`, `TextInput.AlignVCenter`. |
| `contentWidth` | real, read-only | How wide the text is, whatever the width of the item. |
| `contentHeight` | real, read-only | How high the text is. |
| `padding` | real | Room around the text. `leftPadding` and so on for one side. |
| `renderType` | choice | Who draws the letters: Qt, the system, or as curves, which stay sharp when they are scaled. One of `TextInput.QtRendering`, `TextInput.NativeRendering`, `TextInput.CurveRendering`. |
| `onAccepted` | signal | Return was pressed, and what's written fits. |
| `onEditingFinished` | signal | Return was pressed, or the keyboard went elsewhere. |
| `onTextEdited` | signal | Someone wrote, not a script. |
| `clear()` | function | Empties it. |
| `select(start, end)` | function | Selects from one place to another. |
| `selectAll()` | function | Selects everything. |
| `deselect()` | function | Selects nothing. |
| `insert(position, text)` | function | Puts text at a place. |
| `remove(start, end)` | function | Takes the text between two places away. |
| `copy()` | function | Puts the selection on the clipboard. |
| `cut()` | function | Puts the selection on the clipboard and takes it away. |
| `paste()` | function | Puts what's on the clipboard at the cursor. |
| `undo()` | function | Takes the last change back. |
| `redo()` | function | Does it again. |
| `getText(start, end)` | function | The text between two places. |

*Also there:* `activeFocusOnPress`, `autoScroll`, `bottomPadding`, `cursorRectangle`, `inputMethodComposing`, `leftPadding`, `length`, `mouseSelectionMode`, `overwriteMode`, `passwordCharacter`, `passwordMaskDelay`, `persistentSelection`, `rightPadding`, `topPadding`, `ensureVisible()`, `moveCursorSelection()`, `positionAt()`, `positionToRectangle()`, `selectWord()`.

## TextEdit

Several lines to write in, without a frame. [`TextArea`](controls.md#textarea) is one with it.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-textedit.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What is written. |
| `textFormat` | choice | Plain, with tags, or Markdown. One of `TextEdit.PlainText`, `TextEdit.RichText`, `TextEdit.AutoText`, `TextEdit.MarkdownText`. |
| `wrapMode` | choice | Where a line may end. One of `TextEdit.NoWrap`, `TextEdit.WordWrap`, `TextEdit.WrapAnywhere`, `TextEdit.WrapAtWordBoundaryOrAnywhere`, `TextEdit.Wrap`. |
| `readOnly` | bool | Whether it can only be read and copied. Good for text to select. |
| `cursorPosition` | int | Where the cursor is. |
| `cursorRectangle` | rect, read-only | Where that is, in pixels. To scroll there. |
| `selectedText` | string, read-only | What is selected. |
| `length` | int, read-only | How many letters it has. |
| `lineCount` | int, read-only | How many lines. |
| `persistentSelection` | bool | Whether the selection stays when the keyboard goes elsewhere. |
| `tabStopDistance` | real | How far the Tab key goes. |
| `textDocument` | TextDocument | The document behind it, for syntax colors from C++. |
| `inputMethodHints` | choice | What an on-screen keyboard should look like: `Qt.ImhDigitsOnly`, `Qt.ImhEmailCharactersOnly`, `Qt.ImhNoPredictiveText`. |
| `cursorVisible` | bool | Whether the cursor is shown. |
| `cursorDelegate` | Component | What the cursor looks like. |
| `selectionStart` | int, read-only | Where the selection begins. |
| `selectionEnd` | int, read-only | Where the selection ends. |
| `selectByMouse` | bool | Whether the mouse selects. |
| `selectionColor` | color | The background of what is selected. |
| `selectedTextColor` | color | The text of what is selected. |
| `preeditText` | string, read-only | What an on-screen keyboard is still composing. It isn't in `text` yet. |
| `canUndo` | bool, read-only | Whether there's something to undo. |
| `canRedo` | bool, read-only | Whether there's something to redo. |
| `canPaste` | bool, read-only | Whether the clipboard has something for it. |
| `color` | color | Its color. |
| `font` | font | Its font: `font.pixelSize`, `font.bold`, `font.family`, `font.weight`, `font.italic`, `font.letterSpacing`. |
| `horizontalAlignment` | choice | Left, right, centered or justified. Needs a `width`. One of `TextEdit.AlignLeft`, `TextEdit.AlignRight`, `TextEdit.AlignHCenter`, `TextEdit.AlignJustify`. |
| `verticalAlignment` | choice | Top, middle or bottom. Needs a `height`. One of `TextEdit.AlignTop`, `TextEdit.AlignBottom`, `TextEdit.AlignVCenter`. |
| `contentWidth` | real, read-only | How wide the text is, whatever the width of the item. |
| `contentHeight` | real, read-only | How high the text is. |
| `padding` | real | Room around the text. `leftPadding` and so on for one side. |
| `hoveredLink` | string, read-only | The link the mouse is over. |
| `renderType` | choice | Who draws the letters: Qt, the system, or as curves, which stay sharp when they are scaled. One of `TextEdit.QtRendering`, `TextEdit.NativeRendering`, `TextEdit.CurveRendering`. |
| `baseUrl` | url | Where pictures and links in it are looked for. |
| `onTextEdited` | signal | Someone wrote, not a script. |
| `onEditingFinished` | signal | The keyboard went elsewhere. |
| `onLinkActivated` | signal (link) | A link was pressed. |
| `onLinkHovered` | signal (link) | The mouse has gone onto a link, or off it. |
| `append(text)` | function | Adds a paragraph at the end. |
| `clear()` | function | Empties it. |
| `insert(position, text)` | function | Puts text at a place. |
| `remove(start, end)` | function | Takes the text between two places away. |
| `select(start, end)` | function | Selects from one place to another. |
| `selectAll()` | function | Selects everything. |
| `selectWord()` | function | Selects the word at the cursor. |
| `copy()` | function | Puts the selection on the clipboard. |
| `cut()` | function | Puts the selection on the clipboard and takes it away. |
| `paste()` | function | Puts what's on the clipboard at the cursor. |
| `undo()` | function | Takes the last change back. |
| `redo()` | function | Does it again. |
| `getText(start, end)` | function | The text between two places. |
| `getFormattedText(start, end)` | function | The same with its formatting. |
| `positionAt(x, y)` | function | The place in the text at a point. |
| `positionToRectangle(int)` | function | Where a place in the text is, in pixels. |
| `linkAt(x, y)` | function | The link at a point. |
| `deselect()` | function | Selects nothing. |

*Also there:* `activeFocusOnPress`, `bottomPadding`, `cursorSelection`, `inputMethodComposing`, `leftPadding`, `mouseSelectionMode`, `overwriteMode`, `paintedHeight`, `paintedWidth`, `rightPadding`, `selectByKeyboard`, `textMargin`, `topPadding`, `moveCursorSelection()`.

## FontLoader

Loads a font from a file or the web.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-fontloader.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The file, a `.ttf` or `.otf`. |
| `font` | font, read-only | The font, for others: `font: loader.font`. |
| `name` | string, read-only | The name of its family. |
| `status` | choice, read-only | Whether it's there: `FontLoader.Ready`. Also `FontLoader.Null`, `FontLoader.Loading`, `FontLoader.Error`. |

## FontMetrics

The measures of a font.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-fontmetrics.html)

| Name | Kind | What it is |
|---|---|---|
| `font` | font | Which one. |
| `height` | real, read-only | How high a line is. |
| `lineSpacing` | real, read-only | From one line to the next. |
| `ascent` | real, read-only | From the baseline up. |
| `descent` | real, read-only | From the baseline down. |
| `averageCharacterWidth` | real, read-only | How wide a letter is on average. |
| `advanceWidth(text)` | function | How wide a text would be. |
| `boundingRect(text)` | function | The rectangle a text would fill. |
| `elidedText(text, mode, width, flags)` | function | A text, cut to a width with …. |

*Also there:* `capitalHeight`, `leading`, `lineWidth`, `maximumCharacterWidth`, `minimumLeftBearing`, `minimumRightBearing`, `overlinePosition`, `strikeOutPosition`, `underlinePosition`, `xHeight`, `tightBoundingRect()`.

## TextMetrics

The measures of one text.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-textmetrics.html)

| Name | Kind | What it is |
|---|---|---|
| `font` | font | In this font. |
| `text` | string | This text. |
| `width` | real, read-only | How wide it is. |
| `height` | real, read-only | How high it is. |
| `advanceWidth` | real, read-only | Where the next one would begin. |
| `elide` | choice | Where to cut it. One of `Qt.ElideLeft`, `Qt.ElideRight`, `Qt.ElideMiddle`, `Qt.ElideNone`. |
| `elideWidth` | real | At which width. |
| `elidedText` | string, read-only | What is left then. |
| `boundingRect` | rect, read-only | The rectangle it fills. |

*Also there:* `renderType`, `tightBoundingRect`.

## FontInfo

What the system really took for a font you asked for.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-fontinfo.html)

| Name | Kind | What it is |
|---|---|---|
| `family` | string, read-only | The family it took. |
| `pixelSize` | int, read-only | The size. |
| `fixedPitch` | bool, read-only | Whether all letters are equally wide. |

*Also there:* `bold`, `font`, `italic`, `pointSize`, `style`, `styleName`, `variableAxes`, `weight`.

## IntValidator

Lets only whole numbers through. For `validator`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-intvalidator.html)

| Name | Kind | What it is |
|---|---|---|
| `bottom` | int | The least. |
| `top` | int | The most. |

*Also there:* `locale`.

```qml
TextField {
    width: 120
    placeholderText: "1 to 100"
    inputMethodHints: Qt.ImhDigitsOnly
    validator: IntValidator { bottom: 1; top: 100 }
}
```

## DoubleValidator

Lets only numbers through.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-doublevalidator.html)

| Name | Kind | What it is |
|---|---|---|
| `bottom` | real | The least. |
| `top` | real | The most. |
| `decimals` | int | How many places after the point. |
| `notation` | choice | Whether 1e3 is allowed. One of `DoubleValidator.StandardNotation`, `DoubleValidator.ScientificNotation`. |

*Also there:* `locale`.

## RegularExpressionValidator

Lets through what fits a pattern.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-regularexpressionvalidator.html)

| Name | Kind | What it is |
|---|---|---|
| `regularExpression` | regular expression | The pattern: `/[A-Z]{2}\d+/`. |

## TextDocument

The document behind a `TextEdit`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-textdocument.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The file it's from. |
| `modified` | bool | Whether it has changed. |
| `save()` | function | Writes it back. |
| `saveAs(url)` | function | Writes it to another file. |

*Also there:* `errorString`, `status`.

## TextSelection

What is selected in a `TextEdit`, to format it.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-textselection.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | The selected text. |
| `font` | font | Its font. Setting it formats it. |
| `color` | color | Its color. |
| `alignment` | choice | How its paragraphs are aligned. One of `Qt.AlignLeft`, `Qt.AlignLeading`, `Qt.AlignRight`, `Qt.AlignTrailing`, `Qt.AlignHCenter`, `Qt.AlignJustify`, `Qt.AlignAbsolute`, `Qt.AlignTop`, `Qt.AlignBottom`, `Qt.AlignVCenter`, `Qt.AlignBaseline`, `Qt.AlignCenter`. |
| `linkTo(destination)` | function | Makes it a link. |

*Also there:* `document`, `selectionEnd`, `selectionStart`, `duplicate()`, `moveSelectionEnd()`, `moveSelectionStart()`.
