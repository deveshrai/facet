import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Pane {
    id: page
    width: 390
    height: 700

    TextStats {
        id: stats
        text: field.text
    }

    component Number: ColumnLayout {
        property alias value: value.text
        property alias about: about.text
        Label { id: value; font.pixelSize: 30; horizontalAlignment: Text.AlignHCenter; Layout.fillWidth: true }
        Label { id: about; opacity: 0.6; horizontalAlignment: Text.AlignHCenter; Layout.fillWidth: true }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        TextArea {
            id: field
            Layout.fillWidth: true
            Layout.preferredHeight: 240
            wrapMode: TextArea.Wrap
            placeholderText: "Write or paste a text"
            text: "the sea was calm.  the boats lay in the harbor, and the sea birds sat on the boats. nobody was in a hurry."
        }
        Button {
            text: "Tidy up"
            onClicked: field.text = stats.tidied()
        }
        RowLayout {
            Layout.fillWidth: true
            uniformCellSizes: true
            Number { value: stats.words; about: "words"; Layout.fillWidth: true }
            Number { value: stats.sentences; about: "sentences"; Layout.fillWidth: true }
            Number { value: stats.minutes.toFixed(1); about: "minutes"; Layout.fillWidth: true }
        }
        Repeater {
            model: stats.often
            RowLayout {
                required property var modelData
                Layout.fillWidth: true
                spacing: 12
                Label { text: parent.modelData.word; Layout.preferredWidth: 110; elide: Text.ElideRight }
                ProgressBar { value: parent.modelData.times / stats.often[0].times; Layout.fillWidth: true }
                Label { text: parent.modelData.times }
            }
        }
        Item { Layout.fillHeight: true }
    }
}
