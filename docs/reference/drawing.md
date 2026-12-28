<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Drawing and effects

Outlines with [`Shape`](#shape), free drawing with [`Canvas`](#canvas), shadows and blur.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[Shape](#shape) · [ShapePath](#shapepath) · [Path](#path) · [PathLine](#pathline) · [PathMove](#pathmove) · [PathQuad](#pathquad) · [PathCubic](#pathcubic) · [PathArc](#patharc) · [PathAngleArc](#pathanglearc) · [PathCurve](#pathcurve) · [PathPolyline](#pathpolyline) · [PathMultiline](#pathmultiline) · [PathRectangle](#pathrectangle) · [PathSvg](#pathsvg) · [PathText](#pathtext) · [PathAttribute](#pathattribute) · [PathPercent](#pathpercent) · [LinearGradient](#lineargradient) · [RadialGradient](#radialgradient) · [ConicalGradient](#conicalgradient) · [Canvas](#canvas) · [MultiEffect](#multieffect) · [RectangularShadow](#rectangularshadow) · [ShaderEffect](#shadereffect) · [ShaderEffectSource](#shadereffectsource) · [VectorImage](#vectorimage)

## Shape

Draws the outlines in it. In `QtQuick.Shapes`.

`import QtQuick.Shapes` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shapes-shape.html)

| Name | Kind | What it is |
|---|---|---|
| `preferredRendererType` | choice | How it's drawn. `Shape.CurveRenderer` has smooth edges. Also `Shape.UnknownRenderer`, `Shape.GeometryRenderer`, `Shape.NvprRenderer`, `Shape.SoftwareRenderer`. |
| `fillMode` | choice | What to do when it's larger or smaller than the item. One of `Shape.NoResize`, `Shape.PreserveAspectFit`, `Shape.PreserveAspectCrop`, `Shape.Stretch`. |
| `boundingRect` | rect, read-only | The rectangle around what is drawn. |
| `containsMode` | choice | Whether a hit counts in its rectangle or in the shape. One of `Shape.BoundingRectContains`, `Shape.FillContains`. |
| `asynchronous` | bool | Whether it's prepared in the background. |
| `status` | choice, read-only | How far it is. One of `Shape.Null`, `Shape.Ready`, `Shape.Processing`. |

*Also there:* `horizontalAlignment`, `rendererType`, `vendorExtensionsEnabled`, `verticalAlignment`.

```qml
Shape {
    id: ring
    property real value: 0.7
    width: 100
    height: 100
    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        strokeColor: "#334fb8d8"
        strokeWidth: 10
        fillColor: "transparent"
        PathAngleArc { centerX: 50; centerY: 50; radiusX: 44; radiusY: 44; startAngle: 0; sweepAngle: 360 }
    }
    ShapePath {
        strokeColor: "#4fb8d8"
        strokeWidth: 10
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
        PathAngleArc { centerX: 50; centerY: 50; radiusX: 44; radiusY: 44; startAngle: -90; sweepAngle: 360 * ring.value }
    }
}
```

## ShapePath

One outline: its color, its line and its way.

`import QtQuick.Shapes` · has all that [`Path`](#path) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shapes-shapepath.html)

| Name | Kind | What it is |
|---|---|---|
| `strokeColor` | color | The color of the line. `"transparent"` for none. |
| `strokeWidth` | real | How thick it is. -1 for none. |
| `fillColor` | color | What it's filled with. |
| `fillGradient` | ShapeGradient | A `LinearGradient`, `RadialGradient` or `ConicalGradient` instead. |
| `fillRule` | choice | What's inside when it crosses itself. One of `ShapePath.OddEvenFill`, `ShapePath.WindingFill`. |
| `capStyle` | choice | How the ends look: `ShapePath.RoundCap`. Also `ShapePath.FlatCap`, `ShapePath.SquareCap`. |
| `joinStyle` | choice | How the corners look. One of `ShapePath.MiterJoin`, `ShapePath.BevelJoin`, `ShapePath.RoundJoin`. |
| `strokeStyle` | choice | Solid or dashed. One of `ShapePath.SolidLine`, `ShapePath.DashLine`. |
| `dashPattern` | list of real | How long the dashes and the gaps are. |
| `dashOffset` | real | Where in the pattern it begins. Animate it for marching ants. |
| `trim` | ShapeTrim | Draws only a part of it: `trim.start`, `trim.end`, from 0 to 1. |

*Also there:* `cosmeticStroke`, `fillItem`, `fillTransform`, `miterLimit`, `pathHints`, `scale`, `strokeGradient`.

## Path

A way made of pieces, one after the other. For `PathView`, `PathAnimation` and `ShapePath`.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-path.html)

| Name | Kind | What it is |
|---|---|---|
| `startX` | real | Where it begins, from the left. |
| `startY` | real | Where it begins, from the top. |
| `closed` | bool, read-only | Whether it comes back to where it began. |
| `pathElements` | list of PathElement | The pieces. They can just be written inside. |
| `scale` | size | Makes all of it larger or smaller. |
| `pointAtPercent(t)` | function | The point at a part of it, from 0 to 1. |

*Also there:* `asynchronous`, `simplify`.

## PathLine

A straight line.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathline.html)

| Name | Kind | What it is |
|---|---|---|
| `x` | real | To where, from the left. |
| `y` | real | To where, from the top. |
| `relativeX` | real | To where, from the point before. |
| `relativeY` | real | The same from top to bottom. |

## PathMove

Goes there without drawing.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathmove.html)

| Name | Kind | What it is |
|---|---|---|
| `x` | real | To where, from the left. |
| `y` | real | To where, from the top. |
| `relativeX` | real | To where, from the point before. |
| `relativeY` | real | The same from top to bottom. |

## PathQuad

A curve with one point that pulls it.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathquad.html)

| Name | Kind | What it is |
|---|---|---|
| `controlX` | real | That point, from the left. |
| `controlY` | real | That point, from the top. |
| `x` | real | To where, from the left. |
| `y` | real | To where, from the top. |
| `relativeX` | real | To where, from the point before. |
| `relativeY` | real | The same from top to bottom. |

*Also there:* `relativeControlX`, `relativeControlY`.

## PathCubic

A curve with two points that pull it.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathcubic.html)

| Name | Kind | What it is |
|---|---|---|
| `control1X` | real | The first one. So with `control1Y`. |
| `control2X` | real | The second one. So with `control2Y`. |
| `x` | real | To where, from the left. |
| `y` | real | To where, from the top. |
| `relativeX` | real | To where, from the point before. |
| `relativeY` | real | The same from top to bottom. |

*Also there:* `control1Y`, `control2Y`, `relativeControl1X`, `relativeControl1Y`, `relativeControl2X`, `relativeControl2Y`.

## PathArc

A part of a circle to a point.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-patharc.html)

| Name | Kind | What it is |
|---|---|---|
| `radiusX` | real | Its radius. |
| `radiusY` | real | Its radius from top to bottom. |
| `useLargeArc` | bool | Whether it takes the long way round. |
| `direction` | choice | Clockwise or the other way. One of `PathArc.Clockwise`, `PathArc.Counterclockwise`. |
| `x` | real | To where, from the left. |
| `y` | real | To where, from the top. |
| `relativeX` | real | To where, from the point before. |
| `relativeY` | real | The same from top to bottom. |

*Also there:* `xAxisRotation`.

## PathAngleArc

A part of a circle around a middle, by angles.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathanglearc.html)

| Name | Kind | What it is |
|---|---|---|
| `centerX` | real | The middle, from the left. |
| `centerY` | real | The middle, from the top. |
| `radiusX` | real | The radius. |
| `radiusY` | real | The radius from top to bottom. |
| `startAngle` | real | Where it begins, in degrees. 0 is on the right, and it goes clockwise. |
| `sweepAngle` | real | How far it goes. |
| `moveToStart` | bool | Whether it's joined to the piece before. |

*Also there:* `relativeX`, `relativeY`, `x`, `y`.

```qml
Shape {
    id: ring
    property real value: 0.7
    width: 100
    height: 100
    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        strokeColor: "#334fb8d8"
        strokeWidth: 10
        fillColor: "transparent"
        PathAngleArc { centerX: 50; centerY: 50; radiusX: 44; radiusY: 44; startAngle: 0; sweepAngle: 360 }
    }
    ShapePath {
        strokeColor: "#4fb8d8"
        strokeWidth: 10
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
        PathAngleArc { centerX: 50; centerY: 50; radiusX: 44; radiusY: 44; startAngle: -90; sweepAngle: 360 * ring.value }
    }
}
```

## PathCurve

A smooth curve through points, one `PathCurve` for each.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathcurve.html)

*Also there:* `relativeX`, `relativeY`, `x`, `y`.

## PathPolyline

Lines through a list of points.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathpolyline.html)

| Name | Kind | What it is |
|---|---|---|
| `path` | var | The points: `[Qt.point(0, 0), Qt.point(10, 20)]`. |

*Also there:* `start`, `relativeX`, `relativeY`, `x`, `y`.

## PathMultiline

Several of those.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathmultiline.html)

| Name | Kind | What it is |
|---|---|---|
| `paths` | var | The lists. |

*Also there:* `start`, `relativeX`, `relativeY`, `x`, `y`.

## PathRectangle

A rectangle, with round corners if you like.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathrectangle.html)

| Name | Kind | What it is |
|---|---|---|
| `width` | real | How wide. |
| `height` | real | How high. |
| `radius` | real | How round the corners are. |
| `bevel` | bool | Whether the corners are cut instead. |

*Also there:* `bottomLeftBevel`, `bottomLeftRadius`, `bottomRightBevel`, `bottomRightRadius`, `strokeAdjustment`, `topLeftBevel`, `topLeftRadius`, `topRightBevel`, `topRightRadius`, `relativeX`, `relativeY`, `x`, `y`.

## PathSvg

A way as it's written in an SVG file.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathsvg.html)

| Name | Kind | What it is |
|---|---|---|
| `path` | string | The text: `"M 0 0 L 50 80 Z"`. |

*Also there:* `relativeX`, `relativeY`, `x`, `y`.

## PathText

The outlines of a text.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathtext.html)

| Name | Kind | What it is |
|---|---|---|
| `text` | string | What it says. |
| `font` | font | In which font. |
| `x` | real | Where it begins. |
| `y` | real | Where it begins, from the top. |

*Also there:* `height`, `width`.

## PathAttribute

A value that changes along a `PathView`, such as a size.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathattribute.html)

| Name | Kind | What it is |
|---|---|---|
| `name` | string | What it's called. An entry reads it as `PathView.name`. |
| `value` | real | What it is here. |

## PathPercent

How many of the entries of a `PathView` are up to here.

`import QtQuick` · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-pathpercent.html)

| Name | Kind | What it is |
|---|---|---|
| `value` | real | From 0 to 1. |

## LinearGradient

Colors along a line, for `ShapePath.fillGradient`.

`import QtQuick.Shapes` · has all that [`Gradient`](items.md#gradient) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shapes-lineargradient.html)

| Name | Kind | What it is |
|---|---|---|
| `x1` | real | Where it begins. So with `y1`. |
| `x2` | real | Where it ends. So with `y2`. |
| `spread` | choice | What comes after the end. One of `LinearGradient.PadSpread`, `LinearGradient.ReflectSpread`, `LinearGradient.RepeatSpread`. |

*Also there:* `y1`, `y2`.

## RadialGradient

Colors from the middle outwards.

`import QtQuick.Shapes` · has all that [`Gradient`](items.md#gradient) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shapes-radialgradient.html)

| Name | Kind | What it is |
|---|---|---|
| `centerX` | real | The middle, from the left. |
| `centerY` | real | The middle, from the top. |
| `centerRadius` | real | How large it is. |
| `focalX` | real | Where the first color is. Usually the middle. |
| `focalY` | real | The same from the top. |
| `spread` | choice | What comes after the end. One of `RadialGradient.PadSpread`, `RadialGradient.ReflectSpread`, `RadialGradient.RepeatSpread`. |

*Also there:* `focalRadius`.

## ConicalGradient

Colors around the middle, like the hand of a clock.

`import QtQuick.Shapes` · has all that [`Gradient`](items.md#gradient) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shapes-conicalgradient.html)

| Name | Kind | What it is |
|---|---|---|
| `centerX` | real | The middle, from the left. |
| `centerY` | real | The middle, from the top. |
| `angle` | real | Where it begins. |
| `spread` | choice | What comes after the end. One of `ConicalGradient.PadSpread`, `ConicalGradient.ReflectSpread`, `ConicalGradient.RepeatSpread`. |

## Canvas

Drawing with JavaScript, with the commands web pages have. Slower than `Shape` if it changes all the time.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-canvas.html)

| Name | Kind | What it is |
|---|---|---|
| `available` | bool, read-only | Whether it can be drawn on yet. |
| `renderStrategy` | choice | Whether it's drawn in the program's own time or beside it. One of `Canvas.Immediate`, `Canvas.Threaded`, `Canvas.Cooperative`. |
| `canvasSize` | size | How large it is, if it's more than what shows. |
| `onPaint` | signal (region) | Draw now. Get the brush with `getContext("2d")`. |
| `onImageLoaded` | signal | A picture is there. |
| `getContext()` | function | The brush: `getContext("2d")`. |
| `requestPaint()` | function | Asks to be drawn again. It isn't by itself when a value changes. |
| `loadImage(url, sourceSize)` | function | Loads a picture for `drawImage`. |
| `isImageLoaded(url)` | function | Whether it's there. |
| `save(filename, imageSize)` | function | Writes it to a file. |
| `toDataURL(type)` | function | Gives it as a text. |

*Also there:* `canvasWindow`, `context`, `contextType`, `renderTarget`, `tileSize`, `onPainted`, `cancelRequestAnimationFrame()`, `isImageError()`, `isImageLoading()`, `requestAnimationFrame()`, `unloadImage()`.

```qml
Canvas {
    width: 160
    height: 100
    onPaint: {
        const c = getContext("2d")
        c.reset()
        c.strokeStyle = "#4fb8d8"
        c.lineWidth = 3
        c.beginPath()
        for (let x = 0; x <= width; ++x)
            c.lineTo(x, height / 2 + Math.sin(x / 12) * 30)
        c.stroke()
    }
}
```

## MultiEffect

Blur, shadow, colors and a mask for another item. In `QtQuick.Effects`.

`import QtQuick.Effects` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-effects-multieffect.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | Item | Which item. Not needed in `layer.effect`. |
| `blurEnabled` | bool | Whether it's blurred. |
| `blur` | real | How much, from 0 to 1. |
| `blurMax` | int | How much 1 is, in pixels. |
| `shadowEnabled` | bool | Whether it has a shadow. |
| `shadowColor` | color | The color of it. |
| `shadowBlur` | real | How soft it is. |
| `shadowHorizontalOffset` | real | How far to the right it falls. |
| `shadowVerticalOffset` | real | How far down it falls. |
| `shadowOpacity` | real | How strong it is. |
| `shadowScale` | real | How large it is. |
| `brightness` | real | From -1 to 1, 0 being as it is. |
| `contrast` | real | From -1 to 1. |
| `saturation` | real | From -1, gray, to 1. |
| `colorization` | real | How much it's colored in one color, from 0 to 1. |
| `colorizationColor` | color | Which one. |
| `maskEnabled` | bool | Whether only a part shows. |
| `maskSource` | Item | An item that says which: where it isn't see-through. It needs `layer.enabled: true`. |
| `maskInverted` | bool | Whether it's the other way round. |
| `maskThresholdMin` | real | How solid the mask has to be there. |
| `autoPaddingEnabled` | bool | Whether it makes room for blur and shadow. |

*Also there:* `blurMultiplier`, `fragmentShader`, `hasProxySource`, `itemRect`, `maskSpreadAtMax`, `maskSpreadAtMin`, `maskThresholdMax`, `paddingRect`, `vertexShader`.

```qml
Rectangle {
    width: 160
    height: 100
    color: "#4fb8d8"

    layer.enabled: true
    layer.effect: MultiEffect {
        blurEnabled: true
        blur: 0.4
        saturation: 0.2
    }
}
```

## RectangularShadow

A soft shadow for a box. Quicker than a `MultiEffect`.

`import QtQuick.Effects` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-effects-rectangularshadow.html)

| Name | Kind | What it is |
|---|---|---|
| `radius` | real | How round the corners are. The same as in the box. |
| `blur` | real | How soft it is. |
| `spread` | real | How much larger than the box. |
| `offset` | vector2d | Where it falls: `offset.y: 4`. |
| `color` | color | Its color: `"#60000000"`. |
| `cached` | bool | Whether it's drawn once and kept. |

*Also there:* `bottomLeftRadius`, `bottomRightRadius`, `material`, `topLeftRadius`, `topRightRadius`.

```qml
Item {
    width: 180
    height: 110

    RectangularShadow {
        anchors.fill: card
        offset.y: 4
        blur: 18
        radius: card.radius
        color: "#60000000"
    }
    Rectangle {
        id: card
        anchors.fill: parent
        radius: 14
        color: "white"
    }
}
```

## ShaderEffect

Draws with a program for the graphics processor. Facet can't make those files: they come from Qt's `qsb`.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shadereffect.html)

| Name | Kind | What it is |
|---|---|---|
| `fragmentShader` | url | The program for the colors, a `.qsb` file. |
| `vertexShader` | url | The program for the corners. |
| `blending` | bool | Whether what's below shines through. |
| `status` | choice, read-only | Whether it works. One of `ShaderEffect.Compiled`, `ShaderEffect.Uncompiled`, `ShaderEffect.Error`. |

*Also there:* `cullMode`, `log`, `mesh`, `supportsAtlasTextures`.

## ShaderEffectSource

An item as a picture, for a `ShaderEffect` or to show it twice.

`import QtQuick` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-shadereffectsource.html)

| Name | Kind | What it is |
|---|---|---|
| `sourceItem` | Item | Which item. |
| `live` | bool | Whether it follows the item. |
| `hideSource` | bool | Whether the item itself is hidden. |
| `sourceRect` | rect | Which part of it. |
| `recursive` | bool | Whether it can contain itself. |
| `scheduleUpdate()` | function | Takes a new picture, if it isn't live. |

*Also there:* `format`, `mipmap`, `samples`, `textureMirroring`, `textureSize`, `wrapMode`.

## VectorImage

An SVG or Lottie file, drawn as shapes, so it's sharp at any size. In `QtQuick.VectorImage`.

`import QtQuick.VectorImage` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtquick-vectorimage-vectorimage.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The file. |
| `fillMode` | choice | What to do when it has other proportions. One of `VectorImage.NoResize`, `VectorImage.PreserveAspectFit`, `VectorImage.PreserveAspectCrop`, `VectorImage.Stretch`. |
| `preferredRendererType` | choice | How it's drawn. One of `VectorImage.GeometryRenderer`, `VectorImage.CurveRenderer`. |

*Also there:* `animations`, `assumeTrustedSource`, `asynchronous`, `asynchronousShapes`, `generatedItem`, `retainWhileLoading`, `status`.
