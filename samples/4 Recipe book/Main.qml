import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: "Recipes"
    color: Look.page

    property int chosen: -1
    readonly property bool wide: width >= 700

    onClosing: close => {
        if (!wide && stack.depth > 1) {
            close.accepted = false
            stack.pop()
        }
    }

    header: ToolBar {
        contentHeight: 56
        background: Rectangle { color: Look.accent }

        ToolButton {
            anchors.verticalCenter: parent.verticalCenter
            visible: !window.wide && stack.depth > 1
            text: "‹"
            font.pixelSize: 28
            palette.buttonText: "white"
            background: null
            onClicked: stack.pop()
        }
        Text {
            anchors.centerIn: parent
            text: window.title
            color: "white"
            font.pixelSize: 19
            font.bold: true
        }
    }

    StackView {
        id: stack
        anchors.fill: parent
        visible: !window.wide
        initialItem: list
    }
    Row {
        anchors.fill: parent
        visible: window.wide

        RecipeList {
            width: 300
            height: parent.height
            chosen: Math.max(0, window.chosen)
            onOpened: index => window.chosen = index
        }
        RecipePage {
            width: parent.width - 300
            height: parent.height
            recipe: Recipes.all[Math.max(0, window.chosen)]
        }
    }

    Component {
        id: list
        RecipeList {
            onOpened: index => {
                window.chosen = index
                stack.push(recipe)
            }
        }
    }
    Component {
        id: recipe
        RecipePage { recipe: Recipes.all[window.chosen] }
    }
}
