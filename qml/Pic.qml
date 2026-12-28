import QtQuick
import QtQuick.Shapes

// One of Icons' pictures.
Item {
    id: pic
    property var paths: ["", ""]
    property color color: "gray"
    property real size: 18
    implicitWidth: size
    implicitHeight: size

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            scale: Qt.size(pic.size / 24, pic.size / 24)
            strokeColor: pic.color
            strokeWidth: pic.size / 24 * 1.7
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: pic.paths[0] }
        }
        ShapePath {
            scale: Qt.size(pic.size / 24, pic.size / 24)
            strokeWidth: -1
            fillColor: pic.color
            PathSvg { path: pic.paths[1] }
        }
    }
}
