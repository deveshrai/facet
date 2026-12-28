import QtQuick
import QtQuick.Controls.Basic

Flickable {
    id: page
    property var recipe: Recipes.all[0]
    contentHeight: content.height + 2 * Look.margin
    clip: true
    ScrollBar.vertical: ScrollBar {}

    Column {
        id: content
        x: Look.margin
        y: Look.margin
        width: Math.min(page.width - 2 * Look.margin, 600)
        spacing: 10

        Text { text: page.recipe.sign; font.pixelSize: 72 }
        Text { width: parent.width; text: page.recipe.name; color: Look.text; font.pixelSize: 30; font.bold: true; wrapMode: Text.Wrap }
        Text { text: page.recipe.minutes + " minutes"; color: Look.accent; font.pixelSize: 15 }

        Text { topPadding: 14; text: "You need"; color: Look.text; font.pixelSize: 18; font.bold: true }
        Repeater {
            model: page.recipe.needs
            CheckBox {
                id: need
                required property string modelData
                text: modelData
                palette { windowText: Look.text; text: Look.accent; base: Look.card; mid: Look.faint }
                opacity: checked ? 0.5 : 1
            }
        }

        Text { topPadding: 14; text: "How it's done"; color: Look.text; font.pixelSize: 18; font.bold: true }
        Repeater {
            model: page.recipe.steps
            Text {
                required property string modelData
                required property int index
                width: content.width
                text: (index + 1) + ".  " + modelData
                color: Look.text
                font.pixelSize: 16
                lineHeight: 1.3
                wrapMode: Text.Wrap
            }
        }
    }
}
