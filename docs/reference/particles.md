<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Particles

Sparks, smoke and snow. In `QtQuick.Particles`. A `ParticleSystem` holds an `Emitter`, which makes them, a painter, which draws them, and affectors, which push them around.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[ParticleSystem](#particlesystem) · [Emitter](#emitter) · [ImageParticle](#imageparticle) · [ItemParticle](#itemparticle) · [Gravity](#gravity) · [Turbulence](#turbulence) · [Wander](#wander) · [Friction](#friction) · [Attractor](#attractor) · [Age](#age) · [AngleDirection](#angledirection) · [PointDirection](#pointdirection) · [TargetDirection](#targetdirection) · [TrailEmitter](#trailemitter) · [ParticleGroup](#particlegroup) · [EllipseShape](#ellipseshape) · [RectangleShape](#rectangleshape) · [LineShape](#lineshape) · [MaskShape](#maskshape)

## ParticleSystem

Holds the others together.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-particlesystem.html)

| Name | Kind | What it is |
|---|---|---|
| `running` | bool | Whether it runs. |
| `paused` | bool | Whether it's held. |
| `empty` | bool, read-only | Whether there are no particles. |
| `start()` | function | Begins. |
| `stop()` | function | Ends it. |
| `reset()` | function | Takes all particles away. |
| `restart()` | function | Begins again. |

*Also there:* `duration()`, `pause()`, `resume()`.

## Emitter

Makes particles.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-emitter.html)

| Name | Kind | What it is |
|---|---|---|
| `emitRate` | real | How many in a second. |
| `lifeSpan` | int | How long each lives, in milliseconds. |
| `lifeSpanVariation` | int | How much that differs. |
| `size` | real | How large they are. |
| `sizeVariation` | real | How much that differs. |
| `endSize` | real | How large they are at the end. |
| `velocity` | NullVector | Which way they fly and how fast, for example an `AngleDirection`. |
| `acceleration` | NullVector | How that changes. |
| `shape` | ParticleExtruder | Where they begin. Without it, anywhere in the emitter. |
| `maximumEmitted` | int | How many at most. |
| `enabled` | bool | Whether it makes any. |
| `group` | string | A name for them. |
| `burst(num, x, y)` | function | Makes many at once. |
| `pulse(milliseconds)` | function | Makes some for a while. |

*Also there:* `startTime`, `system`, `velocityFromMovement`, `reset()`.

## ImageParticle

Draws each as a picture.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-imageparticle.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The picture. |
| `color` | color | In which color. |
| `colorVariation` | real | How much that differs. |
| `alpha` | real | How solid. |
| `rotation` | real | How far they're turned. |
| `rotationVariation` | real | How much that differs. |
| `entryEffect` | choice | How they come and go. One of `ImageParticle.None`, `ImageParticle.Fade`, `ImageParticle.Scale`. |

*Also there:* `alphaVariation`, `autoRotation`, `blueVariation`, `colorTable`, `greenVariation`, `opacityTable`, `redVariation`, `rotationVelocity`, `rotationVelocityVariation`, `sizeTable`, `sprites`, `spritesInterpolate`, `status`, `xVector`, `yVector`, `groups`, `system`.

## ItemParticle

Draws each as an item.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-itemparticle.html)

| Name | Kind | What it is |
|---|---|---|
| `delegate` | Component | Which one. |
| `fade` | bool | Whether they fade in and out. |

*Also there:* `freeze()`, `give()`, `take()`, `unfreeze()`, `groups`, `system`.

## Gravity

Pulls them.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-gravity.html)

| Name | Kind | What it is |
|---|---|---|
| `magnitude` | real | How strongly. |
| `angle` | real | Which way. 90 is down. |

*Also there:* `acceleration`, `enabled`, `groups`, `once`, `shape`, `system`, `whenCollidingWith`, `onAffected`.

## Turbulence

Whirls them around.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-turbulence.html)

| Name | Kind | What it is |
|---|---|---|
| `strength` | real | How strongly. |

*Also there:* `noiseSource`, `enabled`, `groups`, `once`, `shape`, `system`, `whenCollidingWith`, `onAffected`.

## Wander

Lets them stray.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-wander.html)

| Name | Kind | What it is |
|---|---|---|
| `xVariance` | real | How much from left to right. |
| `yVariance` | real | How much from top to bottom. |
| `pace` | real | How quickly. |

*Also there:* `affectedParameter`, `enabled`, `groups`, `once`, `shape`, `system`, `whenCollidingWith`, `onAffected`.

## Friction

Slows them down.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-friction.html)

| Name | Kind | What it is |
|---|---|---|
| `factor` | real | How much. |
| `threshold` | real | Down to which speed. |

*Also there:* `enabled`, `groups`, `once`, `shape`, `system`, `whenCollidingWith`, `onAffected`.

## Attractor

Pulls them to a point, or away from it.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-attractor.html)

| Name | Kind | What it is |
|---|---|---|
| `pointX` | real | That point, from the left. |
| `pointY` | real | That point, from the top. |
| `strength` | real | How strongly. Below 0, away. |

*Also there:* `affectedParameter`, `proportionalToDistance`, `enabled`, `groups`, `once`, `shape`, `system`, `whenCollidingWith`, `onAffected`.

## Age

Makes them older, or ends them.

`import QtQuick.Particles` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-age.html)

| Name | Kind | What it is |
|---|---|---|
| `lifeLeft` | int | How long they still have. |

*Also there:* `enabled`, `groups`, `once`, `shape`, `system`, `whenCollidingWith`, `onAffected`.

## AngleDirection

A direction by angle.

`import QtQuick.Particles` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-angledirection.html)

| Name | Kind | What it is |
|---|---|---|
| `angle` | real | Which way, in degrees. 0 is to the right, 90 down. |
| `angleVariation` | real | How much that differs. |
| `magnitude` | real | How far. |
| `magnitudeVariation` | real | How much that differs. |

## PointDirection

A direction by x and y.

`import QtQuick.Particles` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-pointdirection.html)

| Name | Kind | What it is |
|---|---|---|
| `x` | real | How far to the right. |
| `y` | real | How far down. |
| `xVariation` | real | How much that differs. |
| `yVariation` | real | The same from top to bottom. |

## TargetDirection

A direction to a point or an item.

`import QtQuick.Particles` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-targetdirection.html)

| Name | Kind | What it is |
|---|---|---|
| `targetX` | real | That point, from the left. |
| `targetY` | real | That point, from the top. |
| `targetItem` | Item | Or the item. |
| `magnitude` | real | How far. |

*Also there:* `magnitudeVariation`, `proportionalMagnitude`, `targetVariation`.

## TrailEmitter

Makes particles where others are. For smoke behind a rocket.

`import QtQuick.Particles` · has all that [`Emitter`](#emitter) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-trailemitter.html)

| Name | Kind | What it is |
|---|---|---|
| `follow` | string | Behind which group. |
| `emitRatePerParticle` | int | How many for each. |

*Also there:* `emitHeight`, `emitShape`, `emitWidth`.

## ParticleGroup

A group with its own behavior, that particles can move on from.

`import QtQuick.Particles` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-particlegroup.html)

| Name | Kind | What it is |
|---|---|---|
| `name` | string | What it's called. |
| `duration` | int | How long they stay. |
| `to` | object | Which groups can follow. |

*Also there:* `particleChildren`, `system`, `durationVariation`, `randomStart`, `onEntered`.

## EllipseShape

Begins in an ellipse.

`import QtQuick.Particles` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-ellipseshape.html)

| Name | Kind | What it is |
|---|---|---|
| `fill` | bool | Whether inside or only on its edge. |

## RectangleShape

Begins in a rectangle.

`import QtQuick.Particles` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-rectangleshape.html)

| Name | Kind | What it is |
|---|---|---|
| `fill` | bool | Whether inside or only on its edge. |

## LineShape

Begins on a line.

`import QtQuick.Particles` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-lineshape.html)

| Name | Kind | What it is |
|---|---|---|
| `mirrored` | bool | Whether it goes the other way. |

## MaskShape

Begins where a picture is solid.

`import QtQuick.Particles` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-particles-maskshape.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The picture. |
