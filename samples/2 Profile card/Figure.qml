import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

ColumnLayout {
    id: figure
    property int value: 0
    property string label: "things"
    spacing: 0
    Layout.fillWidth: true

    Label {
        text: figure.value.toLocaleString(Qt.locale("en_US"), "f", 0)
        font.pixelSize: 22
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        Layout.fillWidth: true
    }
    Label {
        text: figure.label
        font.pixelSize: 12
        opacity: 0.6
        horizontalAlignment: Text.AlignHCenter
        Layout.fillWidth: true
    }
}
