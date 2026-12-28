import QtQuick
import QtQuick.Shapes

Item {
    id: gauge
    property real from: 10
    property real to: 30
    property real value: 21
    property string label: "Living room"
    property real shown: value
    Behavior on shown {
        enabled: !turning.active
        SpringAnimation { spring: 4; damping: 0.35; epsilon: 0.01 }
    }
    property color color: "#ff8a4c"
    readonly property real share: Math.max(0, Math.min(1, (shown - from) / (to - from)))
    signal moved(real value)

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
}
