import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Fields to fill in. Save works once the needed ones are right.
Page {
    id: page
    width: 390
    height: 844

    readonly property bool complete: name.text.trim() !== "" && mail.acceptableInput

    component Caption: Label {
        Layout.topMargin: 10
        font.pixelSize: 13
        opacity: 0.7
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            x: (scroll.availableWidth - width) / 2
            width: Math.min(scroll.availableWidth - 32, 520)
            spacing: 4

            Label {
                Layout.topMargin: 24
                text: qsTr("New contact")
                font.pixelSize: 28
                font.bold: true
            }
            Caption { text: qsTr("Name") }
            TextField { id: name; Layout.fillWidth: true; placeholderText: qsTr("First and last name") }

            Caption { text: qsTr("Email") }
            TextField {
                id: mail
                Layout.fillWidth: true
                placeholderText: "name@example.com"
                inputMethodHints: Qt.ImhEmailCharactersOnly
                validator: RegularExpressionValidator { regularExpression: /[^@\s]+@[^@\s]+\.[^@\s]+/ }
            }
            Label {
                visible: mail.text !== "" && !mail.acceptableInput && !mail.activeFocus
                text: qsTr("This doesn't look like an address")
                color: "#d0453c"
                font.pixelSize: 13
            }

            Caption { text: qsTr("Country") }
            ComboBox { Layout.fillWidth: true; model: [qsTr("Germany"), qsTr("India"), qsTr("United States")] }

            Caption { text: qsTr("Guests") }
            SpinBox { from: 1; to: 10; value: 2 }

            Caption { text: qsTr("Notes") }
            TextArea {
                Layout.fillWidth: true
                Layout.preferredHeight: 110
                wrapMode: TextArea.Wrap
                placeholderText: qsTr("Anything else")
            }
            CheckBox { Layout.topMargin: 6; text: qsTr("Send me news") }

            RowLayout {
                Layout.topMargin: 12
                Layout.bottomMargin: 24
                spacing: 12
                Button { Layout.fillWidth: true; text: qsTr("Cancel") }
                Button {
                    Layout.fillWidth: true
                    text: qsTr("Save")
                    highlighted: true
                    enabled: page.complete
                    onClicked: console.log("save", name.text, mail.text)
                }
            }
        }
    }
}
