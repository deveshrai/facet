import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Settings in groups. To keep them, use Settings from QtCore.
Page {
    id: page
    width: 390
    height: 844

    component Group: ColumnLayout {
        property alias title: heading.text
        spacing: 0
        Layout.fillWidth: true
        Label {
            id: heading
            Layout.topMargin: 20
            Layout.leftMargin: 16
            Layout.bottomMargin: 4
            font.pixelSize: 13
            font.bold: true
            color: "#2f8fb3"
        }
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            x: (scroll.availableWidth - width) / 2
            width: Math.min(scroll.availableWidth, 600)
            spacing: 0

            Label {
                padding: 16
                bottomPadding: 0
                text: qsTr("Settings")
                font.pixelSize: 30
                font.bold: true
            }
            Group {
                title: qsTr("Look")
                RowLayout {
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    Label { Layout.fillWidth: true; text: qsTr("Colors") }
                    ComboBox { model: [qsTr("Like the system"), qsTr("Light"), qsTr("Dark")] }
                }
                RowLayout {
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    Label { text: qsTr("Text size") }
                    Slider { id: size; Layout.fillWidth: true; from: 10; to: 30; value: 16; stepSize: 1 }
                    Label { text: size.value; horizontalAlignment: Text.AlignRight; Layout.preferredWidth: 24 }
                }
            }
            Group {
                title: qsTr("Notifications")
                SwitchDelegate { id: notify; Layout.fillWidth: true; text: qsTr("Allow notifications"); checked: true }
                SwitchDelegate { Layout.fillWidth: true; text: qsTr("Sound"); enabled: notify.checked; checked: true }
                SwitchDelegate { Layout.fillWidth: true; text: qsTr("Vibrate"); enabled: notify.checked }
            }
            Group {
                title: qsTr("Account")
                ItemDelegate { Layout.fillWidth: true; text: qsTr("Change password") }
                ItemDelegate { Layout.fillWidth: true; text: qsTr("Sign out"); onClicked: sure.open() }
            }
            Label {
                Layout.margins: 16
                text: qsTr("Version 1.0")
                opacity: 0.6
            }
        }
    }

    Dialog {
        id: sure
        anchors.centerIn: parent
        modal: true
        title: qsTr("Sign out?")
        standardButtons: Dialog.Yes | Dialog.Cancel
        onAccepted: console.log("signed out")
    }
}
