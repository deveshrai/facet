pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// What someone sees who opens the app for the first time.
Page {
    id: page
    signal done()
    width: 390
    height: 844

    readonly property var steps: [
        { sign: "✎", color: "#2f8fb3", title: qsTr("Write it down"), words: qsTr("Notes, lists and ideas, all in one place.") },
        { sign: "☁", color: "#7c6ff0", title: qsTr("Have it everywhere"), words: qsTr("What you write here is on your other devices too.") },
        { sign: "✓", color: "#2e9e5b", title: qsTr("Get it done"), words: qsTr("Reminders come at the right time, and only then.") }]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24

        SwipeView {
            id: swipe
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            Repeater {
                model: page.steps
                Item {
                    id: step
                    required property var modelData
                    Column {
                        anchors.centerIn: parent
                        width: Math.min(parent.width, 360)
                        spacing: 16
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 160
                            height: 160
                            radius: 80
                            color: step.modelData.color
                            Text { anchors.centerIn: parent; text: step.modelData.sign; color: "white"; font.pixelSize: 72 }
                        }
                        Label {
                            width: parent.width
                            topPadding: 16
                            text: step.modelData.title
                            font.pixelSize: 26
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.Wrap
                        }
                        Label {
                            width: parent.width
                            text: step.modelData.words
                            opacity: 0.7
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }
        }
        PageIndicator {
            Layout.alignment: Qt.AlignHCenter
            count: swipe.count
            currentIndex: swipe.currentIndex
        }
        RowLayout {
            Layout.topMargin: 12
            spacing: 12
            Button {
                Layout.fillWidth: true
                flat: true
                text: qsTr("Skip")
                onClicked: page.done()
            }
            Button {
                Layout.fillWidth: true
                highlighted: true
                text: swipe.currentIndex < swipe.count - 1 ? qsTr("Next") : qsTr("Start")
                onClicked: swipe.currentIndex < swipe.count - 1 ? swipe.incrementCurrentIndex() : page.done()
            }
        }
    }
}
