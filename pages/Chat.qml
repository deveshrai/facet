pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Messages from two sides, and a line to write the next one.
Page {
    id: page
    width: 390
    height: 844

    function send() {
        if (line.text.trim() === "")
            return
        messages.append({ mine: true, words: line.text.trim() })
        line.clear()
        answer.restart()
    }
    Timer {
        id: answer
        interval: 900
        onTriggered: messages.append({ mine: false, words: qsTr("Sounds good!") })
    }

    header: ToolBar {
        Label {
            anchors.centerIn: parent
            text: qsTr("Grace")
            font.pixelSize: 18
            font.bold: true
        }
    }

    ListModel {
        id: messages
        ListElement { mine: false; words: "Hi! Are we still meeting today?" }
        ListElement { mine: true; words: "Yes, at three. I'll bring the drawings." }
        ListElement { mine: false; words: "Great. The usual place?" }
        ListElement { mine: true; words: "The café by the river, if it isn't raining. Otherwise the library." }
    }

    ListView {
        id: list
        anchors.fill: parent
        clip: true
        spacing: 8
        topMargin: 12
        bottomMargin: 12
        model: messages
        onCountChanged: Qt.callLater(positionViewAtEnd)

        delegate: Item {
            id: message
            required property bool mine
            required property string words
            width: ListView.view.width
            height: bubble.height

            Rectangle {
                id: bubble
                x: message.mine ? parent.width - width - 12 : 12
                width: words.width + 28
                height: words.height + 20
                radius: 18
                color: message.mine ? "#2f8fb3" : "#28808080"
                Label {
                    id: words
                    x: 14
                    y: 10
                    width: Math.min(implicitWidth, message.width * 0.72 - 28)
                    text: message.words
                    wrapMode: Text.Wrap
                    color: message.mine ? "white" : line.color // the usual color of text
                }
            }
        }
    }

    footer: Pane {
        padding: 8
        RowLayout {
            anchors.fill: parent
            TextField {
                id: line
                Layout.fillWidth: true
                placeholderText: qsTr("Message")
                onAccepted: page.send()
            }
            Button {
                text: qsTr("Send")
                highlighted: true
                enabled: line.text.trim() !== ""
                onClicked: page.send()
            }
        }
    }
}
