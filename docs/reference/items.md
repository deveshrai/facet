<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Items and pictures

What everything on the screen is made of. Every type you can see is an [`Item`](#item) and has its properties.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[Item](#item) · [Rectangle](#rectangle) · [Gradient](#gradient) · [GradientStop](#gradientstop) · [Image](#image) · [AnimatedImage](#animatedimage) · [BorderImage](#borderimage) · [AnimatedSprite](#animatedsprite) · [Flipable](#flipable) · [Loader](#loader) · [FocusScope](#focusscope) · [Palette](#palette) · [SystemPalette](#systempalette) · [SafeArea](#safearea)

## Item

The base of everything that can be seen. By itself it draws nothing and is used to hold others or to take room.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-item.html)

| Name | Kind | What it is |
|---|---|---|
| `x` | real | How far it is from the left edge of its parent, in pixels. |
| `y` | real | How far it is from the top edge of its parent. Down is more. |
| `z` | real | What lies above what among siblings. More is further to the front. Without it, what comes later in the file. |
| `width` | real | How wide it is. If it isn't set, `implicitWidth`. |
| `height` | real | How high it is. If it isn't set, `implicitHeight`. |
| `implicitWidth` | real | How wide it would like to be, from what is in it. Set it in your own components instead of `width`. |
| `implicitHeight` | real | How high it would like to be, from what is in it. |
| `anchors` | Anchors | Ties its edges to those of its parent or a sibling: `anchors.fill: parent`, `anchors.centerIn: parent`, `anchors.left: other.right`, `anchors.margins: 12`. |
| `left` | anchor line, read-only | Its left edge, for the anchors of others. So are `right`, `top`, `bottom`, `horizontalCenter`, `verticalCenter` and `baseline`. |
| `parent` | Item | The item it is in. Setting it moves it to another. |
| `children` | list of Item | The items in it. |
| `data` | list of QtObject | Everything in it, items or not. It's the default property: what is written inside goes here. |
| `resources` | list of QtObject | What is in it and isn't an item, such as a `Timer`. |
| `visibleChildren` | list of Item | Those of the children that can be seen. |
| `childrenRect` | rect, read-only | The rectangle around all its children: `childrenRect.width`. |
| `visible` | bool | Whether it is shown, with all that's in it. Reading it says whether it can be seen, so it's false if a parent is hidden. |
| `opacity` | real | From 0, see-through, to 1. Counts for all that's in it. |
| `enabled` | bool | Whether it reacts to touch, mouse and keys, with all that's in it. |
| `clip` | bool | Whether what sticks out of it is cut off. |
| `scale` | real | How much larger or smaller it is drawn. 1 is the normal size. Layouts don't notice. |
| `rotation` | real | By how many degrees it is turned, clockwise. |
| `transformOrigin` | choice | The point that stays where it is when it's scaled or turned. One of `Item.TopLeft`, `Item.Top`, `Item.TopRight`, `Item.Left`, `Item.Center`, `Item.Right`, `Item.BottomLeft`, `Item.Bottom`, `Item.BottomRight`. |
| `transform` | list of Transform | A list of `Translate`, `Rotation`, `Scale` and `Matrix4x4`, for more than the simple ones. |
| `state` | string | The name of the state it is in. Empty for the normal one. |
| `states` | list of State | The list of its `State` objects. |
| `transitions` | list of Transition | The list of `Transition` objects for going from one state to another. |
| `focus` | bool | Whether it wants the keyboard. See `activeFocus`. |
| `activeFocus` | bool, read-only | Whether it has the keyboard now. |
| `activeFocusOnTab` | bool | Whether the Tab key stops here. |
| `focusPolicy` | choice | By what it gets the keyboard: Tab, a click, the wheel. One of `Qt.NoFocus`, `Qt.TabFocus`, `Qt.ClickFocus`, `Qt.StrongFocus`, `Qt.WheelFocus`. |
| `layer` | ItemLayer, read-only | Draws the item into a picture first: `layer.enabled: true`. For effects, and to fade several things as one. |
| `antialiasing` | bool | Whether slanted edges are smoothed. |
| `smooth` | bool | Whether pictures in it are smoothed when they are scaled. |
| `palette` | Palette | The colors of the controls in it: `palette.accent`, `palette.windowText`. |
| `baselineOffset` | real | Where the baseline of its text is. |
| `containmentMask` | QtObject | An object that says which points belong to it, for hits on shapes that aren't rectangles. |
| `forceActiveFocus(reason)` | function | Gives it the keyboard. |
| `mapToItem(item, x, y, width, height)` | function | Where a point of this item is in another one: `mapToItem(other, x, y)`. With `null`, in the window. |
| `mapFromItem(item, x, y, width, height)` | function | Where a point of another item is in this one. |
| `mapToGlobal(x, y)` | function | Where a point of this item is on the screen. |
| `mapFromGlobal(x, y)` | function | Where a point of the screen is in this item. |
| `childAt(x, y)` | function | The child at a point, or null. |
| `contains(point)` | function | Whether a point is inside. |
| `grabToImage(callback, targetSize)` | function | Takes a picture of it. The function you pass gets the result, with `saveToFile(name)`. |
| `nextItemInFocusChain(forward)` | function | The item the Tab key would go to. |

*Also there:* `baseline`, `bottom`, `horizontalCenter`, `mutabilityGroup`, `right`, `top`, `transformOriginPoint`, `verticalCenter`.

```qml
Item {
    width: 200
    height: 100
}
```

## Rectangle

A box with a color or a gradient, with a border and round corners if you like. With `radius: width / 2`, a circle.

`import QtQuick` · has all that [`Item`](#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-rectangle.html)

| Name | Kind | What it is |
|---|---|---|
| `color` | color | What it is filled with: `"white"`, `"#4fb8d8"`, `"transparent"`, `Qt.rgba(1, 0, 0, 0.5)`. |
| `border` | Pen | The line around it: `border.width: 1; border.color: "gray"`. It is drawn inside. |
| `radius` | real | How round the corners are. |
| `topLeftRadius` | real | The radius of this corner alone. The others are `topRightRadius`, `bottomLeftRadius` and `bottomRightRadius`. |
| `gradient` | var | A `Gradient` instead of the color, or the number or name of a ready one: `gradient: Gradient.NightFade`. |

*Also there:* `bottomLeftRadius`, `bottomRightRadius`, `topRightRadius`.

```qml
Rectangle {
    width: 160
    height: 100
    radius: 12
    color: "#4fb8d8"
    border.color: "#2b7f99"
    border.width: 1
}
```

## Gradient

Goes from one color to others. For `Rectangle.gradient`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-gradient.html)

| Name | Kind | What it is |
|---|---|---|
| `orientation` | choice | Whether it goes from top to bottom or from left to right. One of `Gradient.Vertical`, `Gradient.Horizontal`. |
| `stops` | list of GradientStop | The `GradientStop` objects in it. |

```qml
Rectangle {
    width: 200
    height: 120
    gradient: Gradient {
        orientation: Gradient.Horizontal
        GradientStop { position: 0; color: "#4fb8d8" }
        GradientStop { position: 1; color: "#c792ea" }
    }
}
```

## GradientStop

A color at a place in a `Gradient`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-gradientstop.html)

| Name | Kind | What it is |
|---|---|---|
| `position` | real | Where, from 0, the beginning, to 1. |
| `color` | color | The color there. |

## Image

A picture from a file or the web: PNG, JPEG, SVG and others.

`import QtQuick` · has all that [`Item`](#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-image.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The file, beside this one, or an address: `"photo.jpg"`, `"https://…"`. |
| `status` | choice, read-only | How far it is: `Image.Loading`, `Image.Ready`, `Image.Error`. Also `Image.Null`. |
| `progress` | real, read-only | How much has been loaded, from 0 to 1. |
| `fillMode` | choice | What to do when the picture has other proportions than the item. `Image.PreserveAspectFit` shows all of it, `Image.PreserveAspectCrop` fills the item. Also `Image.Stretch`, `Image.Tile`, `Image.TileVertically`, `Image.TileHorizontally`, `Image.Pad`. |
| `sourceSize` | size | How large it's loaded. Setting it saves memory with big photos, and makes SVGs sharp. |
| `sourceClipRect` | rect | Loads only this part of it. |
| `asynchronous` | bool | Whether it's loaded in the background, so that nothing stops meanwhile. From the web, it always is. |
| `cache` | bool | Whether it's kept in memory for others with the same source. |
| `mirror` | bool | Whether it's shown from right to left. |
| `mirrorVertically` | bool | Whether it's shown upside down. |
| `mipmap` | bool | Whether it's smoothed better when it's shown much smaller than it is. |
| `autoTransform` | bool | Whether a photo is turned the way the camera noted it. |
| `horizontalAlignment` | choice | Where the picture is in the item, from left to right. One of `Image.AlignLeft`, `Image.AlignRight`, `Image.AlignHCenter`. |
| `verticalAlignment` | choice | Where the picture is in the item, from top to bottom. One of `Image.AlignTop`, `Image.AlignBottom`, `Image.AlignVCenter`. |
| `paintedWidth` | real, read-only | How wide the picture is drawn, without the empty sides. |
| `paintedHeight` | real, read-only | How high the picture is drawn. |
| `retainWhileLoading` | bool | Whether the old picture stays until the new one is there. |
| `colorSpace` | ColorSpace | The color space it's taken to be in. |

*Also there:* `currentFrame`, `frameCount`.

```qml
Image {
    width: 200
    height: 150
    fillMode: Image.PreserveAspectFit
    source: "" // a file beside this one, such as "photo.jpg"
}
```

## AnimatedImage

A picture that moves: GIF or animated WebP. Has all that `Image` has.

`import QtQuick` · has all that [`Image`](#image) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-animatedimage.html)

| Name | Kind | What it is |
|---|---|---|
| `playing` | bool | Whether it runs. |
| `paused` | bool | Whether it's held where it is. |
| `speed` | real | How quickly, 1 being normal. |
| `currentFrame` | int | The picture it's at. |
| `frameCount` | int, read-only | How many pictures it has. |
| `loops` | int | How many times it runs. |
| `onFinished` | signal | It has come to its end. |

*Also there:* `finishBehavior`.

```qml
AnimatedImage {
    width: 200
    height: 150
    fillMode: Image.PreserveAspectFit
    source: "" // a file beside this one, such as "wave.gif"
}
```

## BorderImage

A picture whose corners keep their size while the middle is stretched. For frames and bubbles.

`import QtQuick` · has all that [`Item`](#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-borderimage.html)

| Name | Kind | What it is |
|---|---|---|
| `border` | ScaleGrid | How wide the parts are that aren't stretched: `border.left: 12`. |
| `horizontalTileMode` | choice | Whether the middle is stretched or repeated from left to right. One of `BorderImage.Stretch`, `BorderImage.Repeat`, `BorderImage.Round`. |
| `verticalTileMode` | choice | Whether the middle is stretched or repeated from top to bottom. One of `BorderImage.Stretch`, `BorderImage.Repeat`, `BorderImage.Round`. |
| `source` | url | The file, beside this one, or an address: `"photo.jpg"`, `"https://…"`. |
| `status` | choice, read-only | How far it is: `Image.Loading`, `Image.Ready`, `Image.Error`. One of `BorderImage.Null`, `BorderImage.Ready`, `BorderImage.Loading`, `BorderImage.Error`. |
| `progress` | real, read-only | How much has been loaded, from 0 to 1. |
| `sourceSize` | size, read-only | How large it's loaded. Setting it saves memory with big photos, and makes SVGs sharp. |
| `asynchronous` | bool | Whether it's loaded in the background, so that nothing stops meanwhile. From the web, it always is. |
| `cache` | bool | Whether it's kept in memory for others with the same source. |
| `mirror` | bool | Whether it's shown from right to left. |
| `mirrorVertically` | bool | Whether it's shown upside down. |
| `retainWhileLoading` | bool | Whether the old picture stays until the new one is there. |
| `colorSpace` | ColorSpace | The color space it's taken to be in. |

*Also there:* `currentFrame`, `frameCount`.

## AnimatedSprite

An animation from one picture that has all the frames beside one another.

`import QtQuick` · has all that [`Item`](#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-animatedsprite.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The picture with the frames. |
| `frameCount` | int | How many frames there are. |
| `frameWidth` | int | How wide one is. |
| `frameHeight` | int | How high one is. |
| `frameRate` | real | How many are shown in a second. |
| `frameDuration` | int | How long each is shown, in milliseconds, instead of a rate. |
| `running` | bool | Whether it runs. |
| `loops` | int | How many times. |
| `interpolate` | bool | Whether one frame blends into the next. |
| `currentFrame` | int | The one it's at. |
| `paused` | bool | Whether it's held where it is. |
| `onFinished` | signal | It has come to its end. |
| `start()` | function | Begins from the first frame. |
| `stop()` | function | Ends it. |

*Also there:* `finishBehavior`, `frameSync`, `frameX`, `frameY`, `reverse`, `advance()`, `pause()`, `reset()`, `resetFrameDuration()`, `resetFrameRate()`, `restart()`, `resume()`.

## Flipable

An item with a front and a back, like a card. Turn it with a `Rotation` in `transform`.

`import QtQuick` · has all that [`Item`](#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-flipable.html)

| Name | Kind | What it is |
|---|---|---|
| `front` | Item | What's on the front. |
| `back` | Item | What's on the back. |
| `side` | choice, read-only | Which one can be seen. One of `Flipable.Front`, `Flipable.Back`. |

## Loader

Makes a part of the interface when it's needed, from a file or a `Component`.

`import QtQuick` · has all that [`Item`](#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-loader.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The QML file to load. |
| `sourceComponent` | Component | The `Component` to make, instead of a file. |
| `active` | bool | Whether it should be there. False takes it away again. |
| `item` | QtObject | What was made: `loader.item.title`. |
| `status` | choice, read-only | How far it is: `Loader.Ready`, `Loader.Error`. Also `Loader.Null`, `Loader.Loading`. |
| `asynchronous` | bool | Whether it's made in small steps, so that nothing stops meanwhile. |
| `progress` | real, read-only | How much has been loaded, from 0 to 1. |
| `onLoaded` | signal | It's there. |
| `setSource(source, initialProperties)` | function | Loads a file and gives it values from the start: `setSource("Page.qml", { title: "Hi" })`. |

```qml
Loader {
    active: true
    sourceComponent: Text { text: "Loaded" }
}
```

## FocusScope

An item that remembers which one of those in it has the keyboard. For components with fields in them.

`import QtQuick` · has all that [`Item`](#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-focusscope.html)

## Palette

The colors of a set of controls. Set single ones on a window or an item: `palette.accent: "teal"`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-palette.html)

| Name | Kind | What it is |
|---|---|---|
| `window` | color | The background of windows. |
| `windowText` | color | Text on that. |
| `base` | color | The background of fields and lists. |
| `text` | color | Text in fields. |
| `button` | color | The background of buttons. |
| `buttonText` | color | Text on buttons. |
| `accent` | color | The color for what matters. |
| `highlight` | color | The background of what is selected. |
| `highlightedText` | color | Text on that. |
| `placeholderText` | color | The hint in empty fields. |
| `mid` | color | Used for lines and frames. |
| `link` | color | Links in texts. |
| `disabled` | ColorGroup | The colors of controls that can't be used: `palette.disabled.text`. |
| `inactive` | ColorGroup | The colors in windows that aren't in front. |
| `active` | ColorGroup | The colors in the window in front. |

*Also there:* `alternateBase`, `brightText`, `dark`, `light`, `linkVisited`, `midlight`, `shadow`, `toolTipBase`, `toolTipText`.

## SystemPalette

The colors of the system the app runs on, to draw your own things with.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-systempalette.html)

| Name | Kind | What it is |
|---|---|---|
| `colorGroup` | choice | Whether the active, inactive or disabled ones are given. One of `SystemPalette.Active`, `SystemPalette.Inactive`, `SystemPalette.Disabled`. |
| `window` | color, read-only | The background of windows. |
| `windowText` | color, read-only | Text on that. |
| `base` | color, read-only | The background of fields and lists. |
| `text` | color, read-only | Text in fields. |
| `button` | color, read-only | The background of buttons. |
| `buttonText` | color, read-only | Text on buttons. |
| `accent` | color, read-only | The color for what matters. |
| `highlight` | color, read-only | The background of what is selected. |
| `highlightedText` | color, read-only | Text on that. |
| `placeholderText` | color, read-only | The hint in empty fields. |
| `mid` | color, read-only | Used for lines and frames. |

*Also there:* `alternateBase`, `dark`, `light`, `midlight`, `shadow`.

## SafeArea

How far the camera, round corners and the system's bars reach into an item.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-safearea.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `SafeArea.margins` | MarginsF | The room to leave: `anchors.topMargin: parent.SafeArea.margins.top`. |
| `SafeArea.additionalMargins` | MarginsF | More of it, for those inside. |
