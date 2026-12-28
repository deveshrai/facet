<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Touch, mouse and keys

**Handlers** (`TapHandler`, `DragHandler` …) are written into an item and make it react. Several can be in one. `MouseArea` is the older way: an item of its own.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[PointerHandler](#pointerhandler) · [TapHandler](#taphandler) · [DragHandler](#draghandler) · [PinchHandler](#pinchhandler) · [HoverHandler](#hoverhandler) · [WheelHandler](#wheelhandler) · [PointHandler](#pointhandler) · [MouseArea](#mousearea) · [MultiPointTouchArea](#multipointtoucharea) · [TouchPoint](#touchpoint) · [PinchArea](#pincharea) · [Drag](#drag) · [DropArea](#droparea) · [Keys](#keys) · [KeyNavigation](#keynavigation) · [Shortcut](#shortcut) · [EnterKey](#enterkey) · [InputMethod](#inputmethod) · [KeyEvent](#keyevent) · [MouseEvent](#mouseevent) · [WheelEvent](#wheelevent) · [DragEvent](#dragevent) · [CloseEvent](#closeevent) · [StandardKey](#standardkey)

## PointerHandler

What all handlers have in common.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pointerhandler.html)

| Name | Kind | What it is |
|---|---|---|
| `enabled` | bool | Whether it works. |
| `active` | bool, read-only | Whether it's in use now. |
| `target` | Item | The item it moves or changes. Usually the one it's in. |
| `margin` | real | How far beyond the edge it still reacts. |
| `grabPermissions` | choice | Who may take a touch away from whom. One of `PointerHandler.TakeOverForbidden`, `PointerHandler.CanTakeOverFromHandlersOfSameType`, `PointerHandler.CanTakeOverFromHandlersOfDifferentType`, `PointerHandler.CanTakeOverFromItems`, `PointerHandler.CanTakeOverFromAnything`, `PointerHandler.ApprovesTakeOverByHandlersOfSameType`, `PointerHandler.ApprovesTakeOverByHandlersOfDifferentType`, `PointerHandler.ApprovesTakeOverByItems`, `PointerHandler.ApprovesCancellation`, `PointerHandler.ApprovesTakeOverByAnything`. |
| `dragThreshold` | int | How far a finger has to move before it counts as pulling. |
| `cursorShape` | choice | What the mouse pointer looks like. |
| `onCanceled` | signal (point) | Something else has taken it over. |

## TapHandler

Taps and clicks.

`import QtQuick` · has all that [`PointerHandler`](#pointerhandler) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-taphandler.html)

| Name | Kind | What it is |
|---|---|---|
| `pressed` | bool, read-only | Whether something is pressed. |
| `tapCount` | int, read-only | How many taps came one after the other. |
| `timeHeld` | real, read-only | For how long, in seconds. |
| `longPressThreshold` | real | After how many seconds it counts as held. |
| `gesturePolicy` | choice | What happens when the finger moves away. One of `TapHandler.DragThreshold`, `TapHandler.WithinBounds`, `TapHandler.ReleaseWithinBounds`, `TapHandler.DragWithinBounds`. |
| `exclusiveSignals` | choice | Whether `singleTapped` waits to see that no second one comes. One of `TapHandler.NotExclusive`, `TapHandler.SingleTap`, `TapHandler.DoubleTap`. |
| `acceptedButtons` | choice | Which mouse buttons: `Qt.LeftButton \| Qt.RightButton`. |
| `acceptedDevices` | choice | Touch, mouse or pen. One of `InputDevice.Unknown`, `InputDevice.Mouse`, `InputDevice.TouchScreen`, `InputDevice.TouchPad`, `InputDevice.Puck`, `InputDevice.Stylus`, `InputDevice.Airbrush`, `InputDevice.Keyboard`, `InputDevice.AllDevices`. |
| `acceptedModifiers` | choice | Only with these keys held: `Qt.ControlModifier`. Also `Qt.NoModifier`, `Qt.ShiftModifier`, `Qt.AltModifier`, `Qt.MetaModifier`, `Qt.KeypadModifier`, `Qt.GroupSwitchModifier`, `Qt.KeyboardModifierMask`. |
| `point` | HandlerPoint | Where: `point.position`. |
| `onTapped` | signal (eventPoint) | It was tapped. The arguments say where, and with which button. |
| `onSingleTapped` | signal (eventPoint) | Once. |
| `onDoubleTapped` | signal (eventPoint) | Twice. |
| `onLongPressed` | signal | It has been held. |

*Also there:* `acceptedPointerTypes`.

```qml
TapHandler {
    onTapped: console.log("tapped")
    onLongPressed: console.log("held")
}
```

## DragHandler

Pulling. It moves the item it's in, or with `target: null` only says how far.

`import QtQuick` · has all that [`PointerHandler`](#pointerhandler) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-draghandler.html)

| Name | Kind | What it is |
|---|---|---|
| `activeTranslation` | vector2d | How far since it began, as x and y. |
| `persistentTranslation` | vector2d | How far in all. |
| `xAxis` | DragAxis | Limits from left to right: `xAxis.enabled: false`, `xAxis.minimum: 0`. |
| `yAxis` | DragAxis | Limits from top to bottom. |
| `snapMode` | choice | Whether the item's middle jumps to the finger. One of `DragHandler.NoSnap`, `DragHandler.SnapAuto`, `DragHandler.SnapIfPressedOutsideTarget`, `DragHandler.SnapAlways`. |
| `centroid` | HandlerPoint | Where the finger is: `centroid.position`. |
| `minimumPointCount` | int | With how many fingers. |
| `maximumPointCount` | int | With how many at most. |
| `acceptedButtons` | choice | Which mouse buttons: `Qt.LeftButton \| Qt.RightButton`. |
| `acceptedDevices` | choice | Touch, mouse or pen. One of `InputDevice.Unknown`, `InputDevice.Mouse`, `InputDevice.TouchScreen`, `InputDevice.TouchPad`, `InputDevice.Puck`, `InputDevice.Stylus`, `InputDevice.Airbrush`, `InputDevice.Keyboard`, `InputDevice.AllDevices`. |
| `acceptedModifiers` | choice | Only with these keys held: `Qt.ControlModifier`. Also `Qt.NoModifier`, `Qt.ShiftModifier`, `Qt.AltModifier`, `Qt.MetaModifier`, `Qt.KeypadModifier`, `Qt.GroupSwitchModifier`, `Qt.KeyboardModifierMask`. |

*Also there:* `translation`, `acceptedPointerTypes`.

```qml
Rectangle {
    width: 80
    height: 80
    radius: 12
    color: "#4fb8d8"
    DragHandler {}
}
```

## PinchHandler

Two fingers: larger, smaller and turning.

`import QtQuick` · has all that [`PointerHandler`](#pointerhandler) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pinchhandler.html)

| Name | Kind | What it is |
|---|---|---|
| `activeScale` | real, read-only | How much larger since it began. |
| `activeRotation` | real, read-only | How far turned since it began. |
| `persistentScale` | real | How much larger in all. |
| `persistentRotation` | real | How far turned in all. |
| `minimumScale` | real | The least. |
| `maximumScale` | real | The most. |
| `minimumRotation` | real | How far back it can be turned. |
| `maximumRotation` | real | How far on. |
| `rotationAxis` | DragAxis | Set `rotationAxis.enabled: false` to only scale. |
| `scaleAxis` | DragAxis | Set `scaleAxis.enabled: false` to only turn. |
| `xAxis` | DragAxis | Limits for moving with two fingers. |
| `yAxis` | DragAxis | The same from top to bottom. |
| `activeTranslation` | point, read-only | How far since it began, as x and y. |
| `persistentTranslation` | point | How far in all. |
| `centroid` | HandlerPoint | Where the finger is: `centroid.position`. |
| `minimumPointCount` | int | With how many fingers. |
| `maximumPointCount` | int | With how many at most. |
| `acceptedButtons` | choice | Which mouse buttons: `Qt.LeftButton \| Qt.RightButton`. |
| `acceptedDevices` | choice | Touch, mouse or pen. One of `InputDevice.Unknown`, `InputDevice.Mouse`, `InputDevice.TouchScreen`, `InputDevice.TouchPad`, `InputDevice.Puck`, `InputDevice.Stylus`, `InputDevice.Airbrush`, `InputDevice.Keyboard`, `InputDevice.AllDevices`. |
| `acceptedModifiers` | choice | Only with these keys held: `Qt.ControlModifier`. Also `Qt.NoModifier`, `Qt.ShiftModifier`, `Qt.AltModifier`, `Qt.MetaModifier`, `Qt.KeypadModifier`, `Qt.GroupSwitchModifier`, `Qt.KeyboardModifierMask`. |

*Also there:* `rotation`, `scale`, `translation`, `acceptedPointerTypes`.

```qml
Rectangle {
    width: 200
    height: 200
    color: "#9ad29a"
    PinchHandler {
        minimumScale: 0.5
        maximumScale: 3
    }
}
```

## HoverHandler

Whether the mouse is over it.

`import QtQuick` · has all that [`PointerHandler`](#pointerhandler) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-hoverhandler.html)

| Name | Kind | What it is |
|---|---|---|
| `hovered` | bool, read-only | Whether it is. |
| `blocking` | bool | Whether items below don't notice then. |
| `point` | HandlerPoint | Where: `point.position`. |
| `acceptedButtons` | choice | Which mouse buttons: `Qt.LeftButton \| Qt.RightButton`. |
| `acceptedDevices` | choice | Touch, mouse or pen. One of `InputDevice.Unknown`, `InputDevice.Mouse`, `InputDevice.TouchScreen`, `InputDevice.TouchPad`, `InputDevice.Puck`, `InputDevice.Stylus`, `InputDevice.Airbrush`, `InputDevice.Keyboard`, `InputDevice.AllDevices`. |
| `acceptedModifiers` | choice | Only with these keys held: `Qt.ControlModifier`. Also `Qt.NoModifier`, `Qt.ShiftModifier`, `Qt.AltModifier`, `Qt.MetaModifier`, `Qt.KeypadModifier`, `Qt.GroupSwitchModifier`, `Qt.KeyboardModifierMask`. |

*Also there:* `acceptedPointerTypes`.

```qml
Rectangle {
    width: 120
    height: 60
    radius: 8
    color: hover.hovered ? "#4fb8d8" : "#c9d6de"
    HoverHandler {
        id: hover
        cursorShape: Qt.PointingHandCursor
    }
}
```

## WheelHandler

The mouse wheel.

`import QtQuick` · has all that [`PointerHandler`](#pointerhandler) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-wheelhandler.html)

| Name | Kind | What it is |
|---|---|---|
| `orientation` | choice | Which wheel, up and down or sideways. One of `Qt.Horizontal`, `Qt.Vertical`. |
| `property` | string | Which property of the target it changes, such as `"scale"`. |
| `rotation` | real | How far it was turned, in degrees. |
| `rotationScale` | real | How much of that counts. |
| `acceptedModifiers` | choice | Only with these keys held. One of `Qt.NoModifier`, `Qt.ShiftModifier`, `Qt.ControlModifier`, `Qt.AltModifier`, `Qt.MetaModifier`, `Qt.KeypadModifier`, `Qt.GroupSwitchModifier`, `Qt.KeyboardModifierMask`. |
| `acceptedButtons` | choice | Which mouse buttons: `Qt.LeftButton \| Qt.RightButton`. |
| `acceptedDevices` | choice | Touch, mouse or pen. One of `InputDevice.Unknown`, `InputDevice.Mouse`, `InputDevice.TouchScreen`, `InputDevice.TouchPad`, `InputDevice.Puck`, `InputDevice.Stylus`, `InputDevice.Airbrush`, `InputDevice.Keyboard`, `InputDevice.AllDevices`. |
| `point` | HandlerPoint | Where: `point.position`. |
| `onWheel` | signal (event) | It was turned. |

*Also there:* `activeTimeout`, `blocking`, `invertible`, `targetScaleMultiplier`, `targetTransformAroundCursor`, `acceptedPointerTypes`.

```qml
WheelHandler {
    onWheel: event => console.log(event.angleDelta.y)
}
```

## PointHandler

Follows a finger without taking it from others. For effects where it touches.

`import QtQuick` · has all that [`PointerHandler`](#pointerhandler) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pointhandler.html)

| Name | Kind | What it is |
|---|---|---|
| `point` | HandlerPoint | Where: `point.position`. |
| `translation` | vector2d | How far it has moved. |
| `acceptedButtons` | choice | Which mouse buttons: `Qt.LeftButton \| Qt.RightButton`. |
| `acceptedDevices` | choice | Touch, mouse or pen. One of `InputDevice.Unknown`, `InputDevice.Mouse`, `InputDevice.TouchScreen`, `InputDevice.TouchPad`, `InputDevice.Puck`, `InputDevice.Stylus`, `InputDevice.Airbrush`, `InputDevice.Keyboard`, `InputDevice.AllDevices`. |
| `acceptedModifiers` | choice | Only with these keys held: `Qt.ControlModifier`. Also `Qt.NoModifier`, `Qt.ShiftModifier`, `Qt.AltModifier`, `Qt.MetaModifier`, `Qt.KeypadModifier`, `Qt.GroupSwitchModifier`, `Qt.KeyboardModifierMask`. |

*Also there:* `acceptedPointerTypes`.

## MouseArea

An item without a look, for clicks and movements of the mouse. Works with a finger, too.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-mousearea.html)

| Name | Kind | What it is |
|---|---|---|
| `acceptedButtons` | choice | Which mouse buttons. |
| `pressed` | bool, read-only | Whether one is down. |
| `containsMouse` | bool, read-only | Whether the mouse is over it. Needs `hoverEnabled`. |
| `hoverEnabled` | bool | Whether it notices the mouse without a button. |
| `mouseX` | real, read-only | Where the mouse is, from the left. |
| `mouseY` | real, read-only | Where the mouse is, from the top. |
| `cursorShape` | choice | What the pointer looks like: `Qt.PointingHandCursor`. |
| `drag` | Drag | Lets an item be pulled: `drag.target: parent`, `drag.axis`, `drag.minimumX`. |
| `pressAndHoldInterval` | int | After how many milliseconds it counts as held. |
| `propagateComposedEvents` | bool | Whether clicks can go on to what's below. |
| `preventStealing` | bool | Whether a `Flickable` around it can't take the finger. |
| `onClicked` | signal (mouse) | It was pressed and let go. `mouse` says where. |
| `onDoubleClicked` | signal (mouse) | Twice. |
| `onPressAndHold` | signal (mouse) | It has been held. |
| `onPressed` | signal (mouse) | A button went down. |
| `onReleased` | signal (mouse) | A button went up. |
| `onEntered` | signal | The mouse came. |
| `onExited` | signal | The mouse left. |
| `onCanceled` | signal | Something else has taken it over. |
| `onWheel` | signal (wheel) | The wheel was turned. |

*Also there:* `containsPress`, `enabled`, `pressedButtons`, `scrollGestureEnabled`.

```qml
MouseArea {
    anchors.fill: parent
    onClicked: mouse => console.log(mouse.x, mouse.y)
}
```

## MultiPointTouchArea

Several fingers, each by itself. For drawing and games.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-multipointtoucharea.html)

| Name | Kind | What it is |
|---|---|---|
| `touchPoints` | list of TouchPoint | The fingers, as `TouchPoint` objects. |
| `minimumTouchPoints` | int | With how many it begins. |
| `maximumTouchPoints` | int | How many it takes. |
| `mouseEnabled` | bool | Whether the mouse counts as a finger. |
| `onPressed` | signal (touchPoints) | Fingers have come down. |
| `onUpdated` | signal (touchPoints) | Fingers have moved. |
| `onReleased` | signal (touchPoints) | Fingers have gone. |
| `onPressed` | signal (touchPoints) | A button went down. |
| `onCanceled` | signal (touchPoints) | Something else has taken it over. |

*Also there:* `onGestureStarted`.

## TouchPoint

A finger in a `MultiPointTouchArea`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-touchpoint.html)

| Name | Kind | What it is |
|---|---|---|
| `x` | real, read-only | Where it is, from the left. |
| `y` | real, read-only | Where it is, from the top. |
| `startX` | real, read-only | Where it began. |
| `startY` | real, read-only | Where it began, from the top. |
| `pressed` | bool, read-only | Whether it's down. |
| `pressure` | real, read-only | How hard, from 0 to 1, if the screen knows. |

*Also there:* `area`, `ellipseDiameters`, `pointId`, `previousX`, `previousY`, `rotation`, `sceneX`, `sceneY`, `uniqueId`, `velocity`.

## PinchArea

The older way for two fingers.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pincharea.html)

| Name | Kind | What it is |
|---|---|---|
| `pinch` | Pinch | What it changes: `pinch.target`, `pinch.minimumScale`. |
| `onPinchStarted` | signal (pinch) | It begins. |
| `onPinchUpdated` | signal (pinch) | The fingers have moved. |
| `onPinchFinished` | signal (pinch) | It's over. |

*Also there:* `enabled`, `onSmartZoom`.

## Drag

Makes an item something that can be dropped on a `DropArea`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-drag.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `Drag.active` | bool | Whether it's being pulled. |
| `Drag.source` | QtObject | What the `DropArea` gets to know as its source. |
| `Drag.keys` | list of string | Words that say what it is, so that not everything fits everywhere. |
| `Drag.hotSpot` | point | Which point of it counts. |
| `Drag.mimeData` | object | What other programs get, with `Drag.dragType: Drag.Automatic`. |
| `Drag.dragType` | choice | Whether it stays in the window, or can go to other programs. One of `Drag.None`, `Drag.Automatic`, `Drag.Internal`. |
| `Drag.drop()` | function | Drops it: `onReleased: Drag.drop()`. |

*Also there:* `active`, `axis`, `filterChildren`, `maximumX`, `maximumY`, `minimumX`, `minimumY`, `smoothed`, `target`, `threshold`, `Drag.imageSource`, `Drag.imageSourceSize`, `Drag.proposedAction`, `Drag.supportedActions`, `Drag.target`, `Drag.onDragStarted`, `Drag.cancel()`, `Drag.start()`, `Drag.startDrag()`.

## DropArea

A place where something can be dropped, from the app or from outside.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-droparea.html)

| Name | Kind | What it is |
|---|---|---|
| `containsDrag` | bool, read-only | Whether something is over it. |
| `keys` | list of string | Which kinds it takes. |
| `drag` | DropAreaDrag | What is over it: `drag.source`, `drag.x`. |
| `onEntered` | signal (drag) | Something came. |
| `onExited` | signal | It left again. |
| `onDropped` | signal (drop) | It was dropped. `drop` has `text`, `urls` and `source`. |

## Keys

Keys for the item that has the keyboard (`focus: true`).

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-keys.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `Keys.enabled` | bool | Whether it works. |
| `Keys.forwardTo` | list of Item | Others that get the keys first. |
| `Keys.priority` | choice | Whether it comes before or after what the item does itself. One of `Keys.BeforeItem`, `Keys.AfterItem`. |
| `Keys.onPressed` | signal (event) | Any key went down. `event.key`, `event.text`, `event.modifiers`; `event.accepted = true` keeps it. |
| `Keys.onReleased` | signal (event) | A key went up. |
| `Keys.onReturnPressed` | signal (event) | Return. So with `enterPressed`, `escapePressed`, `spacePressed`, `tabPressed`, `upPressed`, `downPressed`, `leftPressed`, `rightPressed`, `deletePressed`, and `digit0Pressed` to `digit9Pressed`. |
| `Keys.onBackPressed` | signal (event) | Back, on Android. |

```qml
Item {
    focus: true
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Space) {
            console.log("space")
            event.accepted = true
        }
    }
}
```

## KeyNavigation

Where the arrow keys and Tab go from an item.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-keynavigation.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `KeyNavigation.left` | Item | With the left arrow. So with `right`, `up` and `down`. |
| `KeyNavigation.tab` | Item | With Tab. |
| `KeyNavigation.backtab` | Item | With Shift+Tab. |

## Shortcut

A key that works in the whole window.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shortcut.html)

| Name | Kind | What it is |
|---|---|---|
| `sequence` | var | Which one: `"Ctrl+N"` or `StandardKey.New`. On a Mac, Ctrl is the Command key. |
| `sequences` | list | Several for the same. |
| `context` | choice | Whether it works in the window or in the whole app. One of `Qt.WidgetShortcut`, `Qt.WindowShortcut`, `Qt.ApplicationShortcut`, `Qt.WidgetWithChildrenShortcut`. |
| `enabled` | bool | Whether it works now. |
| `autoRepeat` | bool | Whether it goes on while it's held. |
| `nativeText` | string, read-only | How the system writes it, for a hint. |
| `onActivated` | signal | It was pressed. |

*Also there:* `portableText`, `onActivatedAmbiguously`.

```qml
Shortcut {
    sequence: "Ctrl+N"
    onActivated: console.log("new")
}
```

## EnterKey

What the Return key of an on-screen keyboard says.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-enterkey.html)

Written in other objects, or asked there:

| Name | Kind | What it is |
|---|---|---|
| `EnterKey.type` | choice | Which word: `Qt.EnterKeySearch`, `Qt.EnterKeyDone`. Also `Qt.EnterKeyDefault`, `Qt.EnterKeyReturn`, `Qt.EnterKeyGo`, `Qt.EnterKeySend`, `Qt.EnterKeyNext`, `Qt.EnterKeyPrevious`. |

## InputMethod

The on-screen keyboard. Use it as `Qt.inputMethod`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-inputmethod.html)

| Name | Kind | What it is |
|---|---|---|
| `visible` | bool, read-only | Whether it's there. |
| `keyboardRectangle` | rect, read-only | How much of the window it covers. |
| `show()` | function | Shows it. |
| `hide()` | function | Hides it. |
| `commit()` | function | Takes over what is still being composed. |

*Also there:* `anchorRectangle`, `animating`, `cursorRectangle`, `inputDirection`, `inputItemClipRectangle`, `locale`, `invokeAction()`, `reset()`.

## KeyEvent

What a handler of `Keys` gets.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-keyevent.html)

| Name | Kind | What it is |
|---|---|---|
| `key` | int, read-only | Which key: `Qt.Key_Left`. |
| `text` | string, read-only | The letter it writes. |
| `modifiers` | int, read-only | The keys held with it: `event.modifiers & Qt.ShiftModifier`. |
| `isAutoRepeat` | bool, read-only | Whether it comes from holding. |
| `accepted` | bool | Set it to true if you've used it, or others get it as well. |

*Also there:* `count`, `nativeScanCode`, `matches()`.

## MouseEvent

What a handler of `MouseArea` gets.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-mouseevent.html)

| Name | Kind | What it is |
|---|---|---|
| `x` | real, read-only | Where, from the left. |
| `y` | real, read-only | Where, from the top. |
| `button` | int, read-only | Which button. |
| `buttons` | int, read-only | Which ones are down. |
| `modifiers` | int, read-only | The keys held with it. |
| `wasHeld` | bool, read-only | Whether it had been held. |
| `accepted` | bool | Set it to false to let it go on to what's below. |

*Also there:* `isClick`, `source`.

## WheelEvent

What a handler for the wheel gets.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-wheelevent.html)

| Name | Kind | What it is |
|---|---|---|
| `angleDelta` | point, read-only | How far it was turned, as x and y. One notch is 120. |
| `pixelDelta` | point, read-only | How far in pixels, from touch pads. |
| `modifiers` | int, read-only | The keys held with it. |
| `x` | real, read-only | Where, from the left. |
| `y` | real, read-only | Where, from the top. |
| `accepted` | bool | Set it to false to let it go on to what's below. |

*Also there:* `buttons`, `device`, `inverted`, `phase`.

## DragEvent

What a handler of `DropArea` gets.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-dragevent.html)

| Name | Kind | What it is |
|---|---|---|
| `x` | real, read-only | Where, from the left. |
| `y` | real, read-only | Where, from the top. |
| `source` | QtObject | The item that was pulled, if it's from this app. |
| `text` | string, read-only | The text of it. |
| `urls` | list of url | The files or addresses of it. |
| `hasText` | bool, read-only | Whether it has a text. |
| `hasUrls` | bool, read-only | Whether it has files. |
| `accepted` | bool | Whether it was taken. |
| `accept(action)` | function | Takes it. |

*Also there:* `action`, `colorData`, `formats`, `hasColor`, `hasHtml`, `html`, `keys`, `proposedAction`, `supportedActions`, `acceptProposedAction()`, `getDataAsArrayBuffer()`, `getDataAsString()`.

## CloseEvent

What `onClosing` of a window gets.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-closeevent.html)

| Name | Kind | What it is |
|---|---|---|
| `accepted` | bool | Set it to false to keep the window open. |

## StandardKey

The usual keys, as the system has them: `StandardKey.Copy`, `StandardKey.Save`.

`import QtQuick`
