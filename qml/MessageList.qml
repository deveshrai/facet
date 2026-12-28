pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Facet

// What the page says while it runs. A click goes to the line it comes from.
Rectangle {
    id: box
    required property Messages messages
    required property bool touch
    signal picked(int row)
    signal closed()
    signal menu(Item item, int row, bool inFile)

    color: Theme.side

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
        RowLayout {
            Layout.margins: 4
            Layout.leftMargin: 12
            spacing: 2
            Label { Layout.fillWidth: true; text: qsTr("Messages"); color: Theme.faint; font.weight: Font.DemiBold }
            Tool { text: qsTr("Copy"); enabled: box.messages.count > 0; implicitHeight: box.touch ? 40 : 28; onClicked: box.messages.copy() }
            Tool { text: qsTr("Clear"); enabled: box.messages.count > 0; implicitHeight: box.touch ? 40 : 28; onClicked: box.messages.clear() }
            Tool { text: qsTr("Close"); implicitHeight: box.touch ? 40 : 28; onClicked: box.closed() }
        }
        ListView {
            id: view
            objectName: "messageRows"
            property bool atEnd: true // then it goes on to the newest
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: box.messages
            ScrollBar.vertical: ScrollBar {}
            onMovementEnded: atEnd = atYEnd
            onCountChanged: if (atEnd || count === 0) { atEnd = true; Qt.callLater(positionViewAtEnd) }
            onHeightChanged: if (atEnd) Qt.callLater(positionViewAtEnd)
            delegate: AbstractButton {
                id: row
                required property int index
                required text
                required property string place
                required property int times
                required property bool wrong
                required property bool inFile
                width: ListView.view.width
                focusPolicy: Qt.NoFocus
                hoverEnabled: true
                leftPadding: 12
                rightPadding: 14
                topPadding: box.touch ? 11 : 4
                bottomPadding: topPadding
                onClicked: if (inFile) box.picked(index)
                onPressAndHold: box.menu(row, index, inFile)
                TapHandler { acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad; acceptedButtons: Qt.RightButton; onTapped: box.menu(row, row.index, row.inFile) }
                HoverHandler { enabled: row.inFile; cursorShape: Qt.PointingHandCursor }
                background: Rectangle { color: row.inFile && (row.hovered || row.down) ? Theme.chosen : "transparent" }
                contentItem: RowLayout {
                    spacing: 10
                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        Layout.topMargin: 5
                        implicitWidth: 7; implicitHeight: 7; radius: 4
                        color: row.wrong ? "#e5695e" : Theme.line
                    }
                    Text {
                        Layout.fillWidth: true
                        text: row.text
                        textFormat: Text.PlainText // whatever it looks like
                        color: Theme.text
                        wrapMode: Text.Wrap
                        maximumLineCount: 12
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.alignment: Qt.AlignTop
                        visible: row.times > 1
                        text: "×" + row.times
                        color: Theme.faint
                    }
                    Text {
                        Layout.alignment: Qt.AlignTop
                        Layout.maximumWidth: box.width * 0.4
                        text: row.place
                        color: Theme.faint
                        elide: Text.ElideLeft
                    }
                }
            }
            Label {
                anchors { left: parent.left; right: parent.right; margins: 12 }
                y: 4
                visible: view.count === 0
                text: qsTr("Nothing so far. What the page writes with console.log shows here, and mistakes that turn up while it runs.")
                color: Theme.faint
                wrapMode: Text.Wrap
            }
        }
    }
}
