pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Numbers at a glance, in cards that find their place by the width.
Page {
    id: page
    width: 390
    height: 844

    readonly property var week: [12, 19, 9, 24, 31, 22, 28]

    component Card: Pane {
        property string title
        padding: 16
        Layout.fillWidth: true
        background: Rectangle {
            radius: 14
            color: "#1a808080"
        }
    }
    component Number: Card {
        id: number
        property string value
        property real change
        contentItem: Column {
            spacing: 4
            Label { text: number.title; opacity: 0.6; font.pixelSize: 13 }
            Label { text: number.value; font.pixelSize: 26; font.bold: true }
            Label {
                text: (number.change < 0 ? "▼ " : "▲ ") + Math.abs(number.change) + " %"
                color: number.change < 0 ? "#d0453c" : "#2e9e5b"
                font.pixelSize: 13
            }
        }
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth

        GridLayout {
            x: 16
            y: 16
            width: scroll.availableWidth - 32
            columns: width >= 640 ? 4 : 2
            columnSpacing: 12
            rowSpacing: 12

            Label {
                Layout.columnSpan: parent.columns
                text: qsTr("This week")
                font.pixelSize: 30
                font.bold: true
            }
            Number { title: qsTr("Visitors"); value: "1,284"; change: 12.5 }
            Number { title: qsTr("Orders"); value: "145"; change: 4.1 }
            Number { title: qsTr("Income"); value: "€ 3,920"; change: 8 }
            Number { title: qsTr("Returns"); value: "7"; change: -2.3 }

            Card {
                title: qsTr("Orders by day")
                Layout.columnSpan: parent.columns
                contentItem: Column {
                    spacing: 12
                    Label { text: qsTr("Orders by day"); font.bold: true }
                    Row {
                        id: bars
                        width: parent.width
                        height: 180
                        spacing: 8
                        Repeater {
                            model: page.week
                            Item {
                                id: day
                                required property int index
                                required property int modelData
                                width: (bars.width - 6 * bars.spacing) / 7
                                height: bars.height
                                Rectangle {
                                    anchors.bottom: name.top
                                    anchors.bottomMargin: 6
                                    width: parent.width
                                    height: (parent.height - 26) * day.modelData / Math.max(...page.week)
                                    radius: 6
                                    color: day.index === 4 ? "#2f8fb3" : "#804fb8d8"
                                }
                                Label {
                                    id: name
                                    anchors.bottom: parent.bottom
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: Qt.locale().dayName((day.index + 1) % 7, Locale.ShortFormat)
                                    font.pixelSize: 12
                                    opacity: 0.6
                                }
                            }
                        }
                    }
                }
            }
            Card {
                Layout.columnSpan: parent.columns
                Layout.bottomMargin: 24
                contentItem: Column {
                    spacing: 10
                    Label { text: qsTr("Goals"); font.bold: true }
                    Repeater {
                        model: [{ name: qsTr("New customers"), value: 0.7 }, { name: qsTr("Reviews"), value: 0.45 }]
                        Column {
                            id: goal
                            required property var modelData
                            width: parent.width
                            spacing: 6
                            Label { text: goal.modelData.name; font.pixelSize: 13 }
                            ProgressBar { width: parent.width; value: goal.modelData.value }
                        }
                    }
                }
            }
        }
    }
}
