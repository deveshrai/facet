# Tutorial 6: a thermostat

*About 35 minutes. After [tutorial 2](2-profile-card.md).*

A dial that you turn with a finger, drawn from nothing, and a curve of the last day. You'll draw with shapes and with
JavaScript, calculate with angles, and make a control that others can use like one of Qt's.

<!-- samples: 6 Thermostat -->

<img src="../pictures/t6-end.png" width="300" alt="The thermostat">

## 1. An arc

Make a folder `Thermostat` and in it `Gauge.qml`:

<!-- file: Gauge.qml -->
```qml
import QtQuick
import QtQuick.Shapes

Item {
    id: gauge
    property real from: 10
    property real to: 30
    property real value: 21
    property color color: "#ff8a4c"
    readonly property real share: (value - from) / (to - from)

    implicitWidth: 280
    implicitHeight: 280

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "#2c3742"
            strokeWidth: 22
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: gauge.width / 2; centerY: gauge.height / 2
                radiusX: gauge.width / 2 - 20; radiusY: radiusX
                startAngle: 135
                sweepAngle: 270
            }
        }
        ShapePath {
            strokeColor: gauge.color
            strokeWidth: 22
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: gauge.width / 2; centerY: gauge.height / 2
                radiusX: gauge.width / 2 - 20; radiusY: radiusX
                startAngle: 135
                sweepAngle: 270 * gauge.share
            }
        }
    }
}
```

`Shape` draws outlines. Two arcs lie on each other: a dark one all the way round, and a colored one for the value. Angles
are in degrees and go clockwise, with 0 on the right. So 135 is at the lower left, and 270 further is the lower right.

`share` is where the value is between `from` and `to`, as a number from 0 to 1. Change `value: 21` and watch the arc.

`implicitWidth` is how wide the gauge would like to be. Whoever uses it can decide otherwise.

## 2. The knob, the number and the marks

Three things more, below the `Shape`. First the marks around the outside:

<!-- change Gauge.qml: after block "    Shape {" -->
```qml

    Repeater {
        model: 21
        Rectangle {
            required property int index
            readonly property real angle: (135 + 270 * index / 20) * Math.PI / 180
            readonly property real away: gauge.width / 2 - 2
            x: gauge.width / 2 + away * Math.cos(angle) - width / 2
            y: gauge.height / 2 + away * Math.sin(angle) - height / 2
            width: index % 5 === 0 ? 5 : 3
            height: width
            radius: width / 2
            color: index / 20 <= gauge.share ? gauge.color : "#46525f"
        }
    }
```

Sine and cosine give the place on a circle for an angle. JavaScript wants angles in radians, hence `* Math.PI / 180`.

Then the knob at the end of the arc, in the same way:

<!-- change Gauge.qml: after block "    Repeater {" -->
```qml

    Rectangle {
        readonly property real angle: (135 + 270 * gauge.share) * Math.PI / 180
        readonly property real away: gauge.width / 2 - 20
        x: gauge.width / 2 + away * Math.cos(angle) - width / 2
        y: gauge.height / 2 + away * Math.sin(angle) - height / 2
        width: turning.active ? 38 : 32
        height: width
        radius: width / 2
        color: "white"
        Behavior on width { NumberAnimation { duration: 120 } }
    }
    Column {
        anchors.centerIn: parent
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: gauge.value.toFixed(1) + "°"
            color: "white"
            font.pixelSize: gauge.width * 0.2
            font.bold: true
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: gauge.label
            color: "#8593a1"
            font.pixelSize: gauge.width * 0.055
        }
    }

    DragHandler {
        id: turning
        target: null
    }
```

It mentions a `label`, which goes to the other properties:

<!-- change Gauge.qml: after "property real value: 21" -->
```qml
    property string label: "Living room"
```

## 3. Turn it

A `DragHandler` usually moves the object it's in. `target: null` tells it not to; it only says where the finger is. From that
we calculate the value ourselves. Replace the handler:

<!-- change Gauge.qml: replace block "    DragHandler {" -->
```qml
    DragHandler {
        id: turning
        target: null
        onCentroidChanged: {
            if (!active)
                return
            const x = centroid.position.x - gauge.width / 2, y = centroid.position.y - gauge.height / 2
            let angle = Math.atan2(y, x) * 180 / Math.PI - 135
            while (angle < -45)
                angle += 360
            const share = Math.max(0, Math.min(1, angle / 270))
            gauge.moved(Math.round((gauge.from + share * (gauge.to - gauge.from)) * 2) / 2)
        }
    }
```

`Math.atan2` is the way back from a place to its angle. The `while` brings the result into the range of the arc, and the gap at
the bottom counts to whichever end is nearer. `Math.round(… * 2) / 2` makes steps of a half degree.

The handler doesn't set the value. It says what the value would be, with a signal:

<!-- change Gauge.qml: after "readonly property real share" -->
```qml
    signal moved(real value)
```

That's how Qt's own controls are best used, too: the data belongs to the page, the control shows it and reports what the
user wants. While you work on the gauge by itself nobody listens, so turn it from outside, in the next step.

## 4. Use it

`Main.qml`:

<!-- file: Main.qml -->
```qml
import QtQuick

Rectangle {
    id: page
    property real wanted: 21.5
    width: 390
    height: 844
    color: "#12181f"

    Gauge {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 60
        value: page.wanted
        color: page.wanted < 18 ? "#4fb8d8" : page.wanted < 24 ? "#ffb14c" : "#ff6b4c"
        onMoved: value => page.wanted = value
        Behavior on color { ColorAnimation { duration: 250 } }
    }
}
```

Turn it in the preview. Then add a second `Gauge` with `width: 140; height: 140`, for a small one. All of it is
calculated from the width, except for the thickness of the lines. That's worth making right: how?

## 5. A curve with Canvas

`Shape` is for shapes that are known when you write them. For a curve from many values, `Canvas` is handy: it's drawn with
JavaScript, with the same commands as in a web page. `Curve.qml`:

<!-- file: Curve.qml -->
```qml
import QtQuick

Canvas {
    id: curve
    property list<real> values: [19, 18.5, 18, 17.8, 18.2, 19.5, 21, 21.4, 21.2, 20.8, 21, 21.6, 22, 21.7, 20.5, 19.6]
    property color color: "#ffb14c"
    implicitWidth: 340
    implicitHeight: 140

    onValuesChanged: requestPaint()
    onColorChanged: requestPaint()
    onPaint: {
        const c = getContext("2d")
        c.reset()
        if (values.length < 2)
            return
        const low = Math.min(...values) - 0.5, high = Math.max(...values) + 0.5
        const x = i => i * width / (values.length - 1)
        const y = i => height - 4 - (values[i] - low) / (high - low) * (height - 8)

        c.beginPath()
        c.moveTo(x(0), y(0))
        for (let i = 1; i < values.length; ++i) { // from middle to middle, so that it has no corners
            const mx = (x(i - 1) + x(i)) / 2
            c.bezierCurveTo(mx, y(i - 1), mx, y(i), x(i), y(i))
        }
        c.strokeStyle = color
        c.lineWidth = 3
        c.stroke()

        c.lineTo(width, height)
        c.lineTo(0, height)
        c.closePath()
        const fill = c.createLinearGradient(0, 0, 0, height)
        fill.addColorStop(0, Qt.alpha(color, 0.35))
        fill.addColorStop(1, Qt.alpha(color, 0))
        c.fillStyle = fill
        c.fill()
    }
}
```

A `Canvas` is only painted when it's asked to. Bindings don't do that by themselves, so `onValuesChanged` asks for it with
`requestPaint()`. Without it, the curve would stay as it was first drawn.

In `Main.qml`, below the gauge:

<!-- change Main.qml: after block "    Gauge {" -->
```qml
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 16 }
        height: 220
        radius: 20
        color: "#1b232c"

        Text {
            x: 20
            y: 16
            text: "Last 24 hours"
            color: "#8593a1"
            font.pixelSize: 14
        }
        Curve {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 20 }
        }
    }
```

## 6. A little physics

When the value is set by something other than the finger, the arc should glide there. In `Gauge.qml` a property that
follows `value` does it. Below `label`:

<!-- change Gauge.qml: after "property string label" -->
```qml
    property real shown: value
    Behavior on shown {
        enabled: !turning.active
        SpringAnimation { spring: 4; damping: 0.35; epsilon: 0.01 }
    }
```
<!-- change Gauge.qml: replace "readonly property real share" -->
```qml
    readonly property real share: Math.max(0, Math.min(1, (shown - from) / (to - from)))
```

And two buttons in `Main.qml` to see it, below the curve:

<!-- change Main.qml: after block "        height: 220" -->
```qml
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 360
        spacing: 12

        component Preset: Rectangle {
            id: preset
            property string text
            property real degrees
            width: 100
            height: 40
            radius: 20
            color: page.wanted === degrees ? "#2f6f86" : "#1f2b37"
            Text { anchors.centerIn: parent; text: preset.text; color: "white"; font.pixelSize: 14 }
            TapHandler { onTapped: page.wanted = preset.degrees }
        }

        Preset { text: "Night"; degrees: 17 }
        Preset { text: "Day"; degrees: 21.5 }
        Preset { text: "Cozy"; degrees: 24 }
    }
```

`component Preset: Rectangle { … }` is a component inside a file, for things that only this file needs. It's at home in the
list of suggestions right away.

## The whole of Main.qml

<!-- final: Main.qml -->
```qml
import QtQuick

Rectangle {
    id: page
    property real wanted: 21.5
    width: 390
    height: 844
    color: "#12181f"

    Gauge {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 60
        value: page.wanted
        color: page.wanted < 18 ? "#4fb8d8" : page.wanted < 24 ? "#ffb14c" : "#ff6b4c"
        onMoved: value => page.wanted = value
        Behavior on color { ColorAnimation { duration: 250 } }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 16 }
        height: 220
        radius: 20
        color: "#1b232c"

        Text {
            x: 20
            y: 16
            text: "Last 24 hours"
            color: "#8593a1"
            font.pixelSize: 14
        }
        Curve {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 20 }
        }
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 360
        spacing: 12

        component Preset: Rectangle {
            id: preset
            property string text
            property real degrees
            width: 100
            height: 40
            radius: 20
            color: page.wanted === degrees ? "#2f6f86" : "#1f2b37"
            Text { anchors.centerIn: parent; text: preset.text; color: "white"; font.pixelSize: 14 }
            TapHandler { onTapped: page.wanted = preset.degrees }
        }

        Preset { text: "Night"; degrees: 17 }
        Preset { text: "Day"; degrees: 21.5 }
        Preset { text: "Cozy"; degrees: 24 }
    }
}
```
<!-- picture: t6-end.png 390x700 -->

And the finished `Gauge.qml` is in Facet's repository, in
[samples/6 Thermostat](https://github.com/deveshrai/facet/tree/main/samples/6%20Thermostat).

## Try it yourself

- Let people use the gauge with the keyboard: `activeFocusOnTab: true` and `Keys.onUpPressed`.
- Make the thickness of the lines depend on the size.
- Fill the curve with the page's own history: a `Timer` that adds `wanted` to a list each second.

**Next:** [into a real app](7-into-an-app.md).
