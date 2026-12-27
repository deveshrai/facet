import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The way into an app. Connect signIn() to your own.
Page {
    id: page
    width: 390
    height: 844

    property bool busy: false
    function signIn() {
        busy = true
        wait.start() // in place of asking a server
    }
    Timer { id: wait; interval: 1500; onTriggered: page.busy = false }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 360)
        spacing: 14

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 84
            implicitHeight: 84
            radius: 24
            gradient: Gradient {
                GradientStop { position: 0; color: "#4fb8d8" }
                GradientStop { position: 1; color: "#7c6ff0" }
            }
            Text { anchors.centerIn: parent; text: "◆"; color: "white"; font.pixelSize: 40 }
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 12
            text: qsTr("Welcome back")
            font.pixelSize: 28
            font.bold: true
        }
        TextField {
            id: mail
            Layout.fillWidth: true
            placeholderText: qsTr("Email")
            inputMethodHints: Qt.ImhEmailCharactersOnly | Qt.ImhNoAutoUppercase
            onAccepted: secret.forceActiveFocus()
        }
        TextField {
            id: secret
            Layout.fillWidth: true
            placeholderText: qsTr("Password")
            echoMode: reveal.checked ? TextInput.Normal : TextInput.Password
            onAccepted: if (enter.enabled) page.signIn()
        }
        CheckBox { id: reveal; text: qsTr("Show the password") }
        Button {
            id: enter
            Layout.fillWidth: true
            highlighted: true
            text: page.busy ? qsTr("One moment…") : qsTr("Sign in")
            enabled: mail.text !== "" && secret.text !== "" && !page.busy
            onClicked: page.signIn()
        }
        Button {
            Layout.alignment: Qt.AlignHCenter
            flat: true
            text: qsTr("Forgot your password?")
        }
    }
}
