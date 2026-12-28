# Values and JavaScript

What can stand after a colon, and in a function.

[← API reference](README.md)

[Kinds of values](#kinds-of-values) · [Colors](#colors) · [Fonts](#fonts) · [Points, sizes and rectangles](#points-sizes-and-rectangles) ·
[Dates and numbers](#dates-and-numbers) · [Bindings](#bindings) · [Properties, signals and functions of your own](#properties-signals-and-functions-of-your-own) ·
[Qt](#qt) · [Lists](#lists) · [Texts](#texts) · [Math](#math) · [console](#console) · [The web](#the-web) · [Easing](#easing) ·
[Styles of the controls](#styles-of-the-controls) · [Key names](#key-names)

## Kinds of values

| Kind | For example | What it is |
|---|---|---|
| `int` | `42` | A whole number |
| `real` | `0.5` | Any number |
| `string` | `"Hello"` | Text |
| `bool` | `true` | Yes or no |
| `color` | `"#4fb8d8"` | A color |
| `url` | `"photo.jpg"` | A file or an address. Without anything before it, beside this QML file |
| `date` | `new Date()` | A moment |
| `font` | `font.bold: true` | A font, usually set part by part |
| `point`, `size`, `rect` | `Qt.point(1, 2)` | A place, a size, or both |
| `var` | `[1, 2, 3]`, `({ a: 1 })` | Anything: lists, objects, functions |
| `list<string>` | `["a", "b"]` | A list of one kind |
| `Item`, `Timer` … | `other` | An object, by its `id`. `null` for none |

An object as a value needs parentheses, `({ a: 1 })`, because a brace alone begins a piece of script.

## Colors

```qml
Column {
    Rectangle { width: 40; height: 20; color: "tomato" }                       // a name
    Rectangle { width: 40; height: 20; color: "#4fb8d8" }                      // red, green, blue
    Rectangle { width: 40; height: 20; color: "#804fb8d8" }                    // how solid comes first: 80 is half
    Rectangle { width: 40; height: 20; color: Qt.rgba(0.3, 0.7, 0.8, 0.5) }    // each from 0 to 1
    Rectangle { width: 40; height: 20; color: Qt.hsla(0.55, 0.6, 0.6, 1) }     // hue, saturation, lightness
    Rectangle { width: 40; height: 20; color: Qt.alpha("tomato", 0.4) }        // less solid
    Rectangle { width: 40; height: 20; color: Qt.lighter("tomato", 1.3) }
    Rectangle { width: 40; height: 20; color: Qt.darker("tomato", 1.3) }
    Rectangle { width: 40; height: 20; color: Qt.tint("tomato", "#40000000") } // something laid over it
}
```

In a web page the transparency is at the end of `#rrggbbaa`. Here it's at the beginning: `#aarrggbb`.

A color has parts to read and to set: `r`, `g`, `b` and `a`, each from 0 to 1, and `hslHue`, `hslSaturation`, `hslLightness`.

Facet offers the names after a quotation mark: `color: "to` gives *tomato*.

## Fonts

```qml
Text {
    text: "Hello"
    font.family: "Helvetica"
    font.pixelSize: 24
    font.weight: Font.DemiBold
    font.italic: true
    font.letterSpacing: 1
}
```

| Part | |
|---|---|
| `font.pixelSize` | The size in pixels. Use this *or* `pointSize` |
| `font.pointSize` | The size in points, which the system's text size can change |
| `font.family` | The name of the font. One that isn't there is replaced by another |
| `font.bold` | Whether it's bold |
| `font.weight` | `Font.Thin`, `ExtraLight`, `Light`, `Normal`, `Medium`, `DemiBold`, `Bold`, `ExtraBold`, `Black` |
| `font.italic` | Whether it's slanted |
| `font.underline`, `font.strikeout`, `font.overline` | Lines below, through or above it |
| `font.capitalization` | `Font.AllUppercase`, `Font.SmallCaps` and others |
| `font.letterSpacing`, `font.wordSpacing` | More or less room, in pixels |

For a font from a file, see [`FontLoader`](text.md#fontloader).

## Points, sizes and rectangles

`Qt.point(x, y)` has `x` and `y`. `Qt.size(width, height)` has `width` and `height`. `Qt.rect(x, y, width, height)` has all four, and `left`,
`right`, `top` and `bottom`.

## Dates and numbers

```qml
Column {
    readonly property date now: new Date()
    Text { text: parent.now.toLocaleDateString(Qt.locale(), "dddd, d MMMM") }        // Monday, 28 December
    Text { text: Qt.formatTime(parent.now, "hh:mm") }                                // 09:05
    Text { text: (1234.5).toFixed(2) }                                               // 1234.50
    Text { text: (1234.5).toLocaleString(Qt.locale("de_DE"), "f", 2) }               // 1.234,50
    Text { text: (9.9).toLocaleCurrencyString(Qt.locale("en_US")) }                  // $9.90
}
```

In the patterns, `d` is the day, `dd` with a zero, `ddd` and `dddd` its name; `M` to `MMMM` the month; `yy` and `yyyy` the year; `h` the
hour, `mm` the minute, `ss` the second, `ap` morning or afternoon.

`Qt.locale()` is the language and country of the device. `Qt.locale("de_DE")` is a certain one.

## Bindings

```qml
Rectangle {
    id: box
    width: parent.width / 2     // always half of it
    height: width               // always as high as wide
    color: area.pressed ? "tomato" : "steelblue"

    MouseArea {
        id: area
        anchors.fill: parent
        onDoubleClicked: box.height = Qt.binding(() => box.width * 2)
    }
}
```

What stands after a property is worked out again whenever something in it changes. **Setting the property from a script ends that**:
after `box.height = 10` it's 10 for good. `Qt.binding(() => …)` begins a new binding.

`property int left: tasks.length` follows when `tasks` is *set*. After `tasks.push(x)`, which changes the list from inside, nothing
follows. Write `tasks = [...tasks, x]`.

## Properties, signals and functions of your own

```qml
Rectangle {
    id: card
    property string title: "Untitled"          // anyone can set it
    readonly property int length: title.length // nobody can, but it can follow others
    property alias size: label.font.pixelSize  // another name for a property inside
    signal chosen(string what)                 // something that can happen

    function choose() {
        chosen(title)                          // it happens
    }
    onChosen: what => console.log(what)        // and someone listens

    width: 200
    height: 60
    Text { id: label; text: card.title }
    TapHandler { onTapped: card.choose() }
}
```

| | |
|---|---|
| `property int count: 0` | A property. With `var` it takes anything |
| `readonly property …` | Only calculated, never set |
| `required property string name` | Whoever uses this has to give it. In a delegate, the list does |
| `default property alias content: box.data` | What is written inside the component goes there |
| `property alias text: label.text` | Another name for a property of something inside |
| `signal finished()` | Something that can happen. `finished()` makes it happen, `onFinished:` listens |
| `function add(a: int, b: int): int { … }` | A function. The kinds are optional and make mistakes easier to find |
| `component Dot: Rectangle { … }` | A component that only this file has |
| `pragma Singleton` | In the first line: there's one of it for all files |
| `pragma ComponentBehavior: Bound` | In the first line: rows of lists may only use what's declared with `required`, and `id`s |

A handler with one line needs no braces: `onClicked: count += 1`. With several: `onClicked: { …; … }`.

## Qt

| | |
|---|---|
| `Qt.rgba`, `hsla`, `hsva`, `alpha`, `lighter`, `darker`, `tint`, `color` | [Colors](#colors) |
| `Qt.point`, `size`, `rect`, `font` | [Values](#points-sizes-and-rectangles) |
| `Qt.formatDate`, `formatTime`, `formatDateTime`, `locale` | [Dates](#dates-and-numbers) |
| `Qt.binding(f)` | A new [binding](#bindings) |
| `Qt.callLater(f)` | Calls `f` in a moment, and only once if it's asked for several times |
| `Qt.openUrlExternally(url)` | Opens an address in the browser |
| `Qt.resolvedUrl("a.png")` | The full address of a file beside this one |
| `Qt.createComponent("Page.qml")` | A `Component` from a file |
| `Qt.createQmlObject(text, parent)` | An object from a text with QML |
| `Qt.quit()`, `Qt.exit(code)` | Ends the app. In Facet, the preview |
| `Qt.platform.os` | `"android"`, `"osx"`, `"windows"`, `"linux"`, `"ios"`. In a preview: of the device Facet runs on |
| `Qt.styleHints.colorScheme` | `Qt.ColorScheme.Dark` or `Qt.ColorScheme.Light` |
| `Qt.inputMethod` | The [on-screen keyboard](touch.md#inputmethod) |
| `Qt.application` | The [app](logic.md#application) |
| `Qt.md5(text)`, `Qt.btoa(text)`, `Qt.atob(text)` | A fingerprint, and Base64 there and back |
| `qsTr("Hello")` | A text to be translated. Facet shows it as it is |

It also has the names of many choices, such as `Qt.AlignHCenter`, `Qt.LeftButton`, `Qt.Horizontal` and `Qt.Key_Left`. Where a
property takes one, Facet offers them.

## Lists

```qml
Item {
    property var numbers: [5, 3, 8]
    Component.onCompleted: {
        console.log(numbers.length, numbers[0])                    // 3 5
        console.log(numbers.map(n => n * 2))                       // each one changed
        console.log(numbers.filter(n => n > 4))                    // only some
        console.log(numbers.reduce((sum, n) => sum + n, 0))        // all in one
        console.log(numbers.find(n => n > 5))                      // the first that fits
        console.log(numbers.some(n => n > 7), numbers.includes(3)) // whether there is one
        console.log([...numbers].sort((a, b) => a - b))            // a sorted copy
        numbers = [...numbers, 13]                                 // one more. Bindings notice
        numbers = numbers.filter((n, i) => i !== 0)                // without the first
    }
}
```

`sort` and `reverse` change the list itself, hence the copy with `[...numbers]`. And `sort` without a function sorts as texts: 10
before 9.

## Texts

```qml
Item {
    property string name: "  Ada Lovelace "
    Component.onCompleted: {
        const n = name.trim()
        console.log(n.length, n.toUpperCase(), n.toLowerCase())
        console.log(n.split(" "), n.indexOf("L"), n.includes("Love"))
        console.log(n.startsWith("Ada"), n.slice(0, 3), n.replace("Ada", "Augusta Ada"))
        console.log("7".padStart(3, "0"), "ab".repeat(3))
        console.log(`${n} has ${n.length} letters`)
        console.log(parseInt("42 apples"), parseFloat("2.5"), isNaN(parseInt("apples")))
    }
}
```

## Math

| | |
|---|---|
| `Math.min(a, b)`, `Math.max(a, b)` | The smaller, the larger |
| `Math.round(x)`, `floor`, `ceil`, `trunc` | To the nearest whole number, down, up, toward 0 |
| `Math.abs(x)`, `sign` | Without its sign, only its sign |
| `Math.random()` | Anything from 0 to 1. `Math.floor(Math.random() * 6) + 1` is a die |
| `Math.sqrt(x)`, `pow(x, y)`, `hypot(x, y)` | Root, power, the length of a diagonal |
| `Math.sin(x)`, `cos`, `tan`, `atan2(y, x)` | Angles are in radians: `degrees * Math.PI / 180` |
| `Math.exp(x)`, `log(x)`, `log2`, `log10` | Powers of e, and logarithms |
| `Math.PI` | 3.14159… |

To keep a value in a range: `Math.max(0, Math.min(x, 100))`.

## console

| | |
|---|---|
| `console.log(a, b, …)` | Writes a message |
| `console.warn(…)`, `console.error(…)`, `console.info(…)` | The same, marked by how bad it is |
| `console.time("name")`, `console.timeEnd("name")` | How long something takes |
| `console.trace()` | How the script came here |

Facet has no window for messages yet. [Messages from your page](../MANUAL.md#messages-from-your-page) tells where they go.

## The web

```qml
Item {
    id: web
    property string answer
    function load() {
        const request = new XMLHttpRequest()
        request.onload = () => web.answer = request.status === 200 ? request.responseText : "Error " + request.status
        request.onerror = () => web.answer = "No connection"
        request.open("GET", "https://example.com/data.json")
        request.setRequestHeader("Accept", "application/json")
        request.send()
    }
}
```

`JSON.parse(text)` makes an object of an answer, `JSON.stringify(object)` the way back. For sending something:
`request.open("POST", …)`, `request.setRequestHeader("Content-Type", "application/json")`, `request.send(JSON.stringify(data))`.

Files on the device can't be read this way. Put data into a QML or JavaScript file instead. [Tutorial 5](../tutorials/5-weather.md) builds a page
with data from the web.

## Easing

How an animation speeds up and slows down: `easing.type: Easing.OutCubic`.

| | At the beginning: `In…` | At the end: `Out…` | Both: `InOut…` |
|---|---|---|---|
| **Gently** | `InQuad`, `InSine` | `OutQuad`, `OutSine` | `InOutQuad`, `InOutSine` |
| **More** | `InCubic`, `InQuart` | `OutCubic`, `OutQuart` | `InOutCubic`, `InOutQuart` |
| **Strongly** | `InQuint`, `InExpo`, `InCirc` | `OutQuint`, `OutExpo`, `OutCirc` | `InOutQuint`, `InOutExpo`, `InOutCirc` |
| **Beyond the end and back** | `InBack` | `OutBack` | `InOutBack` |
| **Swinging** | `InElastic` | `OutElastic` | `InOutElastic` |
| **Bouncing** | `InBounce` | `OutBounce` | `InOutBounce` |

`Easing.Linear` is even all the way, and is what you get without saying anything. There's `OutIn…` for each as well.

Things that appear or react to a finger look best with `Out…`, such as `OutCubic`: they start at once and come to rest. For `Back` there's
`easing.overshoot`, for `Elastic` `easing.amplitude` and `easing.period`. `Easing.BezierSpline` with `easing.bezierCurve` takes any curve.

## Styles of the controls

The controls have several looks. Which one you get depends on the import:

| Import | Look | In Facet's preview |
|---|---|---|
| `QtQuick.Controls` | The system's own: on Android Material, on a Mac like the Mac | Follows the device Facet runs on |
| `QtQuick.Controls.Material` | Google's Material design | Everywhere the same |
| `QtQuick.Controls.Basic` | Plain and quick. The best to draw your own controls with | Everywhere the same |
| `QtQuick.Controls.Fusion` | Like a desktop program | Everywhere the same |
| `QtQuick.Controls.Universal` | Like Windows 10 | Everywhere the same |
| `QtQuick.Controls.Imagine` | Made of pictures | Everywhere the same |

With the Mac's own look, `background` and `contentItem` can't be replaced.

**Material** has settings that are written on a window or any item, and count for all that's in it:

| | |
|---|---|
| `Material.theme` | `Material.Light`, `Material.Dark`, or `Material.System` to go along with the device |
| `Material.accent` | The color of what's active: `Material.accent: Material.Teal`, or any color |
| `Material.primary` | The color of bars |
| `Material.foreground` | The color of text |
| `Material.background` | The color behind |
| `Material.elevation` | How far something is raised, which gives its shadow |
| `Material.roundedScale` | How round it is: `Material.NotRounded` to `Material.FullScale` |
| `Material.containerStyle` | Whether fields are `Material.Outlined` or `Material.Filled` |

Its colors: `Red`, `Pink`, `Purple`, `DeepPurple`, `Indigo`, `Blue`, `LightBlue`, `Cyan`, `Teal`, `Green`, `LightGreen`, `Lime`, `Yellow`, `Amber`,
`Orange`, `DeepOrange`, `Brown`, `Grey`, `BlueGrey`. `Material.color(Material.Teal, Material.Shade200)` is a lighter one.

**Universal** has `Universal.theme`, `Universal.accent`, `Universal.foreground` and `Universal.background`.

## Key names

For `Keys.onPressed`: letters and digits are `Qt.Key_A` and `Qt.Key_1`. The others: `Key_Space`, `Key_Return` (`Key_Enter` is the one beside the
digits), `Key_Escape`, `Key_Tab`, `Key_Backspace`, `Key_Delete`, `Key_Left`, `Key_Right`, `Key_Up`, `Key_Down`, `Key_Home`, `Key_End`,
`Key_PageUp`, `Key_PageDown`, `Key_F1` and on, and `Key_Back` on Android.

Keys held with it: `event.modifiers & Qt.ControlModifier`, `Qt.ShiftModifier`, `Qt.AltModifier`, `Qt.MetaModifier`. On a Mac,
`ControlModifier` is the Command key and `MetaModifier` is Control.

For a `Shortcut`: `"Ctrl+S"`, `"Ctrl+Shift+Z"`, `"F5"`, `"Alt+Left"`, or a usual one such as `StandardKey.Save`.
