import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Effects

Rectangle {
    id: page
    property int followers: 12840
    property bool following: false
    width: 390
    height: 844
    Material.theme: Material.System
    Material.accent: "#1f8fb3"
    color: Material.backgroundColor

    RectangularShadow {
        anchors.fill: card
        radius: card.radius
        offset.y: 6
        blur: 28
        color: "#40000000"
        scale: card.scale
    }
    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 420)
        height: content.implicitHeight + 48
        radius: 24
        color: page.Material.theme === Material.Dark ? "#2a3138" : "#f2f6f8"
        scale: hover.hovered || tap.pressed ? 1.03 : 1
        Behavior on scale { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

        HoverHandler { id: hover }
        TapHandler { id: tap }

        ColumnLayout {
            id: content
            anchors.fill: parent
            anchors.margins: 24
            spacing: 12

            Avatar {
                name: "Ada Lovelace"
                Layout.alignment: Qt.AlignHCenter
            }

            Label {
                text: "Ada Lovelace"
                font.pixelSize: 26
                font.bold: true
                Layout.alignment: Qt.AlignHCenter
            }
            Label {
                text: "Mathematician. Wrote the first program, for a machine that was never built."
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                opacity: 0.7
                Layout.fillWidth: true
            }
            RowLayout {
                uniformCellSizes: true
                Layout.fillWidth: true
                Layout.topMargin: 8
                Layout.bottomMargin: 8
                Figure { value: 1843; label: "Year" }
                Figure { value: 7; label: "Notes" }
                Figure { value: page.followers; label: "Followers" }
            }
            Button {
                text: page.following ? "Following" : "Follow"
                highlighted: !page.following
                Layout.fillWidth: true
                onClicked: {
                    page.following = !page.following
                    page.followers += page.following ? 1 : -1
                }
            }
        }
    }
}
