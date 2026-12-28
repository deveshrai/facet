import QtQuick
import QtQuick.Controls.Basic

ListView {
    id: list
    property int chosen: -1
    signal opened(int index)

    model: Recipes.all
    spacing: 10
    topMargin: Look.margin
    bottomMargin: Look.margin

    delegate: ItemDelegate {
        id: row
        required property var modelData
        required property int index
        width: ListView.view.width
        height: 76
        leftInset: Look.margin
        rightInset: Look.margin
        leftPadding: 2 * Look.margin
        onClicked: list.opened(index)

        background: Rectangle {
            radius: 14
            color: Look.card
            border.width: 2
            border.color: row.index === list.chosen ? Look.accent : "transparent"
            opacity: row.down ? 0.7 : 1
        }
        contentItem: Row {
            spacing: 14
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: row.modelData.sign
                font.pixelSize: 34
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                Text { text: row.modelData.name; color: Look.text; font.pixelSize: 17; font.bold: true }
                Text { text: row.modelData.minutes + " minutes"; color: Look.faint; font.pixelSize: 13 }
            }
        }
    }
}
