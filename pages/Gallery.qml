pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

// Tiles, as many beside each other as fit. A tap shows one large.
Page {
    id: page
    width: 390
    height: 844

    property int large: -1
    function hue(index) { return (index * 0.13) % 1 }

    GridView {
        id: grid
        anchors.fill: parent
        anchors.margins: 6
        clip: true
        cellWidth: width / Math.max(2, Math.floor(width / 170))
        cellHeight: cellWidth * 1.15
        model: 24

        header: Label {
            padding: 10
            text: qsTr("Pictures")
            font.pixelSize: 30
            font.bold: true
        }
        delegate: Item {
            id: tile
            required property int index
            width: GridView.view.cellWidth
            height: GridView.view.cellHeight

            // In place of an Image { source: … }
            Rectangle {
                id: picture
                anchors { fill: parent; margins: 6; bottomMargin: 30 }
                radius: 14
                scale: tap.pressed ? 0.96 : 1
                Behavior on scale { NumberAnimation { duration: 100 } }
                gradient: Gradient {
                    GradientStop { position: 0; color: Qt.hsla(page.hue(tile.index), 0.6, 0.7, 1) }
                    GradientStop { position: 1; color: Qt.hsla(page.hue(tile.index) + 0.1, 0.6, 0.5, 1) }
                }
                TapHandler { id: tap; onTapped: page.large = tile.index }
            }
            Label {
                anchors { left: picture.left; leftMargin: 4; top: picture.bottom; topMargin: 4 }
                text: qsTr("Picture %1").arg(tile.index + 1)
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#e0000000"
        opacity: page.large >= 0 ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 150 } }
        TapHandler { onTapped: page.large = -1 }

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width, parent.height) - 48
            height: width
            radius: 18
            color: Qt.hsla(page.hue(Math.max(0, page.large)), 0.6, 0.6, 1)
        }
    }
}
