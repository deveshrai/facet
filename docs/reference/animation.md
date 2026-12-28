<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Animation and states

Things that move. The simplest is `Behavior`: every change of a property goes smoothly.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[Behavior](#behavior) · [Animation](#animation) · [PropertyAnimation](#propertyanimation) · [NumberAnimation](#numberanimation) · [ColorAnimation](#coloranimation) · [RotationAnimation](#rotationanimation) · [Vector3dAnimation](#vector3danimation) · [SpringAnimation](#springanimation) · [SmoothedAnimation](#smoothedanimation) · [PauseAnimation](#pauseanimation) · [SequentialAnimation](#sequentialanimation) · [ParallelAnimation](#parallelanimation) · [PropertyAction](#propertyaction) · [ScriptAction](#scriptaction) · [PathAnimation](#pathanimation) · [PathInterpolator](#pathinterpolator) · [AnchorAnimation](#anchoranimation) · [ParentAnimation](#parentanimation) · [Animator](#animator) · [OpacityAnimator](#opacityanimator) · [ScaleAnimator](#scaleanimator) · [RotationAnimator](#rotationanimator) · [XAnimator](#xanimator) · [YAnimator](#yanimator) · [UniformAnimator](#uniformanimator) · [State](#state) · [PropertyChanges](#propertychanges) · [AnchorChanges](#anchorchanges) · [ParentChange](#parentchange) · [StateChangeScript](#statechangescript) · [StateGroup](#stategroup) · [Transition](#transition) · [FrameAnimation](#frameanimation) · [AnimationController](#animationcontroller) · [Translate](#translate) · [Scale](#scale) · [Rotation](#rotation) · [Shear](#shear) · [Matrix4x4](#matrix4x4) · [SpriteSequence](#spritesequence) · [Sprite](#sprite)

## Behavior

How a property changes, whoever changes it: `Behavior on x { NumberAnimation {} }`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-behavior.html)

| Name | Kind | What it is |
|---|---|---|
| `animation` | Animation | How. It can just be written inside. |
| `enabled` | bool | Whether it does. |
| `targetValue` | var, read-only | Where it's going. |

*Also there:* `targetProperty`.

```qml
Rectangle {
    id: growing
    width: 80
    height: 80
    radius: 12
    color: "#4fb8d8"
    Behavior on width { NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }
    TapHandler { onTapped: growing.width = growing.width === 80 ? 160 : 80 }
}
```

## Animation

What all animations have in common.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-animation.html)

| Name | Kind | What it is |
|---|---|---|
| `running` | bool | Whether it runs. Set it to begin. |
| `paused` | bool | Whether it's held. |
| `loops` | int | How many times. `Animation.Infinite` for ever. |
| `alwaysRunToEnd` | bool | Whether it runs to its end when it's stopped. |
| `onStarted` | signal | It has begun. |
| `onStopped` | signal | It has ended, or was stopped. |
| `onFinished` | signal | It has come to its end by itself. |
| `start()` | function | Begins. |
| `stop()` | function | Ends it where it is. |
| `restart()` | function | Begins again. |
| `pause()` | function | Holds it. |
| `resume()` | function | Lets it go on. |
| `complete()` | function | Jumps to the end. |

## PropertyAnimation

Takes a property from one value to another.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-propertyanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | QtObject | Which object. Not needed after `on`, nor in a `Behavior`. |
| `targets` | list of QtObject | Several of them. |
| `property` | string | Which property, as a text. |
| `properties` | string | Several: `"x,y"`. |
| `from` | var | Where it begins. Without it, where it is now. |
| `to` | var | Where it ends. |
| `duration` | int | How long, in milliseconds. 250, if you don't say. |
| `easing` | easing | How it speeds up and slows down: `easing.type: Easing.OutCubic`. See [the curves](javascript.md#easing). |
| `exclude` | list of QtObject | Objects it leaves alone. |

## NumberAnimation

The same for numbers. The one you need most.

`import QtQuick` · has all that [`PropertyAnimation`](#propertyanimation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-numberanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `from` | real | Where it begins. |
| `to` | real | Where it ends. |

```qml
Rectangle {
    id: growing
    width: 80
    height: 80
    radius: 12
    color: "#4fb8d8"
    Behavior on width { NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }
    TapHandler { onTapped: growing.width = growing.width === 80 ? 160 : 80 }
}
```

## ColorAnimation

For colors.

`import QtQuick` · has all that [`PropertyAnimation`](#propertyanimation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-coloranimation.html)

| Name | Kind | What it is |
|---|---|---|
| `from` | color | The first color. |
| `to` | color | The last. |

## RotationAnimation

For angles.

`import QtQuick` · has all that [`PropertyAnimation`](#propertyanimation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-rotationanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `from` | real | Where it begins, in degrees. |
| `to` | real | Where it ends. |
| `direction` | choice | Which way round: `RotationAnimation.Shortest`. Also `RotationAnimation.Numerical`, `RotationAnimation.Clockwise`, `RotationAnimation.Counterclockwise`. |

```qml
Rectangle {
    width: 60
    height: 60
    radius: 12
    color: "#c792ea"
    RotationAnimation on rotation {
        from: 0
        to: 360
        duration: 2000
        loops: Animation.Infinite
    }
}
```

## Vector3dAnimation

For values with x, y and z.

`import QtQuick` · has all that [`PropertyAnimation`](#propertyanimation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-vector3danimation.html)

| Name | Kind | What it is |
|---|---|---|
| `from` | vector3d | Where it begins. |
| `to` | vector3d | Where it ends. |

## SpringAnimation

Follows a value like something on a spring.

`import QtQuick` · has all that [`NumberAnimation`](#numberanimation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-springanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `spring` | real | How strongly it's pulled, from 0 to 5. |
| `damping` | real | How quickly it comes to rest, from 0 to 1. |
| `mass` | real | How heavy it is. |
| `velocity` | real | How fast it can get. |
| `epsilon` | real | How close is close enough to stop. |
| `modulus` | real | Where a circle begins again: 360 for angles. |

```qml
Rectangle {
    id: bouncing
    width: 60
    height: 60
    radius: 30
    color: "#9ad29a"
    Behavior on x { SpringAnimation { spring: 3; damping: 0.2 } }
    TapHandler { onTapped: bouncing.x = bouncing.x > 0 ? 0 : 200 }
}
```

## SmoothedAnimation

Follows a value that keeps changing, without jumps.

`import QtQuick` · has all that [`NumberAnimation`](#numberanimation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-smoothedanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `velocity` | real | How fast, in units per second. -1 to go by `duration`. |
| `reversingMode` | choice | What happens when it has to turn round. One of `SmoothedAnimation.Eased`, `SmoothedAnimation.Immediate`, `SmoothedAnimation.Sync`. |
| `maximumEasingTime` | real | The most time for speeding up and slowing down. |

## PauseAnimation

Waits, in a `SequentialAnimation`.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pauseanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `duration` | int | How long, in milliseconds. |

## SequentialAnimation

One after the other.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-sequentialanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `animations` | list of Animation | Those in it. They can just be written inside. |

```qml
Rectangle {
    id: pulsing
    width: 60
    height: 60
    radius: 30
    color: "#ff8a80"
    SequentialAnimation {
        running: true
        loops: Animation.Infinite
        NumberAnimation { target: pulsing; property: "scale"; to: 1.3; duration: 500; easing.type: Easing.InOutQuad }
        NumberAnimation { target: pulsing; property: "scale"; to: 1; duration: 500; easing.type: Easing.InOutQuad }
    }
}
```

## ParallelAnimation

All at once.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-parallelanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `animations` | list of Animation | Those in it. |

## PropertyAction

Sets a property at once, between animations.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-propertyaction.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | QtObject | Which object. |
| `property` | string | Which property. |
| `value` | var | To what. |

*Also there:* `exclude`, `properties`, `targets`.

## ScriptAction

Runs a script between animations.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-scriptaction.html)

| Name | Kind | What it is |
|---|---|---|
| `script` | script | What to run. |

*Also there:* `scriptName`.

## PathAnimation

Moves an item along a `Path`.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `path` | Path | Which one. |
| `target` | Item | Which item. |
| `duration` | int | How long, in milliseconds. |
| `easing` | easing | How it speeds up and slows down. |
| `orientation` | choice | Whether it turns with the path. One of `PathAnimation.Fixed`, `PathAnimation.RightFirst`, `PathAnimation.LeftFirst`, `PathAnimation.BottomFirst`, `PathAnimation.TopFirst`. |
| `anchorPoint` | point | Which point of the item is on the path. |

*Also there:* `endRotation`, `orientationEntryDuration`, `orientationExitDuration`.

## PathInterpolator

Gives the point at a part of a `Path`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathinterpolator.html)

| Name | Kind | What it is |
|---|---|---|
| `path` | Path | Which one. |
| `progress` | real | How far along, from 0 to 1. |
| `x` | real, read-only | Where that is, from the left. |
| `y` | real, read-only | Where that is, from the top. |
| `angle` | real, read-only | Which way the path goes there. |

## AnchorAnimation

Moves items whose anchors change with a state.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-anchoranimation.html)

| Name | Kind | What it is |
|---|---|---|
| `targets` | list of Item | Which items. |
| `duration` | int | How long, in milliseconds. |
| `easing` | easing | How it speeds up and slows down. |

## ParentAnimation

Moves items that get another parent with a state.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-parentanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | Item | Which item. |
| `newParent` | Item | To which parent. |
| `via` | Item | An item to pass through, so that nothing cuts it off. |

*Also there:* `animations`.

## Animator

Animations that run beside the program and stay smooth while it's busy. The property only changes at the end.

`import QtQuick` · has all that [`Animation`](#animation) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-animator.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | Item | Which item. |
| `from` | real | Where it begins. |
| `to` | real | Where it ends. |
| `duration` | int | How long, in milliseconds. |
| `easing` | easing | How it speeds up and slows down. |

## OpacityAnimator

An `Animator` for `opacity`.

`import QtQuick` · has all that [`Animator`](#animator) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-opacityanimator.html)

## ScaleAnimator

An `Animator` for `scale`.

`import QtQuick` · has all that [`Animator`](#animator) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-scaleanimator.html)

## RotationAnimator

An `Animator` for `rotation`.

`import QtQuick` · has all that [`Animator`](#animator) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-rotationanimator.html)

| Name | Kind | What it is |
|---|---|---|
| `direction` | choice | Which way round. One of `RotationAnimator.Numerical`, `RotationAnimator.Shortest`, `RotationAnimator.Clockwise`, `RotationAnimator.Counterclockwise`. |

## XAnimator

An `Animator` for `x`.

`import QtQuick` · has all that [`Animator`](#animator) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-xanimator.html)

## YAnimator

An `Animator` for `y`.

`import QtQuick` · has all that [`Animator`](#animator) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-yanimator.html)

## UniformAnimator

An `Animator` for a value of a `ShaderEffect`.

`import QtQuick` · has all that [`Animator`](#animator) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-uniformanimator.html)

| Name | Kind | What it is |
|---|---|---|
| `uniform` | string | Which one. |

## State

A look with a name. See [`Item.states`](items.md#item).

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-state.html)

| Name | Kind | What it is |
|---|---|---|
| `name` | string | What it's called. |
| `when` | bool | Goes into it by itself while this is true. |
| `extend` | string | Another state it adds to. |
| `changes` | list of StateOperation | What is different. It can just be written inside. |
| `onCompleted` | signal | It's there, and the transition is over. |

```qml
Rectangle {
    id: lamp
    width: 100
    height: 100
    radius: 50
    color: "#44505c"

    states: State {
        name: "on"
        PropertyChanges { lamp.color: "#ffd166"; lamp.scale: 1.15 }
    }
    transitions: Transition {
        ColorAnimation { duration: 250 }
        NumberAnimation { property: "scale"; duration: 250 }
    }
    TapHandler { onTapped: lamp.state = lamp.state === "on" ? "" : "on" }
}
```

## PropertyChanges

What is different in a `State`: `PropertyChanges { box.color: "red" }`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-propertychanges.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | QtObject | Which object, in the older way of writing it. |
| `restoreEntryValues` | bool | Whether all goes back when the state ends. |
| `explicit` | bool | Whether the values are taken once instead of being bound. |

## AnchorChanges

Other anchors in a `State`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-anchorchanges.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | Item | Which item. |
| `anchors` | AnchorSet | Which ones: `anchors.left: parent.left`. `undefined` takes one away. |

## ParentChange

Another parent in a `State`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-parentchange.html)

| Name | Kind | What it is |
|---|---|---|
| `target` | Item | Which item. |
| `parent` | Item | To which parent. |
| `x` | script | Where it goes there. So with the other properties. |

*Also there:* `height`, `rotation`, `scale`, `width`, `y`.

## StateChangeScript

Runs a script on coming into a `State`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-statechangescript.html)

| Name | Kind | What it is |
|---|---|---|
| `script` | script | What to run. |
| `name` | string | For a `ScriptAction` to run it at another moment. |

## StateGroup

States for something that isn't an item, or a second set of them.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-stategroup.html)

| Name | Kind | What it is |
|---|---|---|
| `state` | string | The name of the current one. |
| `states` | list of State | All of them. |
| `transitions` | list of Transition | The ways between them. |

## Transition

How it goes from one state to another. Lists and popups have them as well.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-transition.html)

| Name | Kind | What it is |
|---|---|---|
| `from` | string | From which state. `"*"` for any. |
| `to` | string | To which. |
| `reversible` | bool | Whether the way back is the same backwards. |
| `animations` | list of Animation | What moves. It can just be written inside. |
| `enabled` | bool | Whether it does. |
| `running` | bool, read-only | Whether it's under way. |

## FrameAnimation

Runs a script for each frame that is drawn. For games and simulations.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-frameanimation.html)

| Name | Kind | What it is |
|---|---|---|
| `running` | bool | Whether it runs. |
| `frameTime` | real, read-only | How long the last frame took, in seconds. |
| `smoothFrameTime` | real, read-only | The same, evened out. |
| `elapsedTime` | real, read-only | How long it has run, in seconds. |
| `currentFrame` | int, read-only | How many frames there were. |
| `paused` | bool | Whether it's held. |
| `onTriggered` | signal | A new frame is due. |
| `start()` | function | Begins. |
| `stop()` | function | Ends it. |
| `reset()` | function | Sets the times to 0. |
| `restart()` | function | Begins again. |
| `pause()` | function | Holds it. |
| `resume()` | function | Lets it go on. |

## AnimationController

Lets a finger or a scroll bar control an animation.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-animationcontroller.html)

| Name | Kind | What it is |
|---|---|---|
| `animation` | Animation | Which one. |
| `progress` | real | How far it is, from 0 to 1. |
| `completeToBeginning()` | function | Goes on from here to its beginning. |
| `completeToEnd()` | function | Goes on from here to its end. |

*Also there:* `updateProgress()`.

## Translate

Moves an item without changing its `x` and `y`. For `Item.transform`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-translate.html)

| Name | Kind | What it is |
|---|---|---|
| `x` | real | How far to the right. |
| `y` | real | How far down. |

## Scale

Makes an item larger or smaller, differently in each direction.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-scale.html)

| Name | Kind | What it is |
|---|---|---|
| `xScale` | real | In width. |
| `yScale` | real | In height. |
| `origin` | vector3d | The point that stays: `origin.x: width / 2`. |

*Also there:* `zScale`.

## Rotation

Turns an item, in depth as well.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-rotation.html)

| Name | Kind | What it is |
|---|---|---|
| `angle` | real | By how many degrees. |
| `origin` | vector3d | The point that stays. |
| `axis` | vector3d | Around which axis: `axis { x: 0; y: 1; z: 0 }` turns it like a door. |
| `distanceToPlane` | real | How far away one looks at it from. |

## Shear

Slants an item.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shear.html)

| Name | Kind | What it is |
|---|---|---|
| `xAngle` | real | By how many degrees from left to right. |
| `yAngle` | real | By how many from top to bottom. |
| `origin` | vector3d | The point that stays. |

*Also there:* `xFactor`, `yFactor`.

## Matrix4x4

All of it at once, as a matrix.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-matrix4x4.html)

| Name | Kind | What it is |
|---|---|---|
| `matrix` | matrix4x4 | Which one. |

## SpriteSequence

Plays one of several `Sprite`s, and goes from one to the next.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-spritesequence.html)

| Name | Kind | What it is |
|---|---|---|
| `sprites` | list of Sprite | Those. |
| `currentSprite` | string, read-only | The one that plays. |
| `goalSprite` | string | The one it should get to. |
| `running` | bool | Whether it runs. |
| `jumpTo(sprite)` | function | Goes to one at once. |

*Also there:* `interpolate`.

## Sprite

An animation in a picture with all its frames. For `SpriteSequence` and `ImageParticle`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-sprite.html)

| Name | Kind | What it is |
|---|---|---|
| `name` | string | What it's called. |
| `source` | url | The picture. |
| `frameCount` | int | How many frames. |
| `frameWidth` | int | How wide one is. |
| `frameHeight` | int | How high one is. |
| `frameDuration` | int | How long each is shown, in milliseconds. |
| `to` | object | Which sprites can follow, and how likely: `to: { "run": 1, "sit": 2 }`. |

*Also there:* `frameDurationVariation`, `frameRate`, `frameRateVariation`, `frameSync`, `frameX`, `frameY`, `frames`, `reverse`, `startImageLoading()`, `duration`, `durationVariation`, `randomStart`, `onEntered`.
