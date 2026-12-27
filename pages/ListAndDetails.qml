pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A list to search, and what is chosen in it: beside it in wide windows, over it in narrow ones.
Page {
    id: page
    width: 390
    height: 844

    readonly property bool wide: width >= 700
    property int chosen: -1
    readonly property var people: [
        { name: "Ada Lovelace", what: "Mathematician", color: "#4fb8d8" },
        { name: "Alan Turing", what: "Computer scientist", color: "#c792ea" },
        { name: "Grace Hopper", what: "Rear admiral", color: "#f2b36b" },
        { name: "Hedy Lamarr", what: "Actor and inventor", color: "#ff8a80" },
        { name: "Katherine Johnson", what: "Mathematician", color: "#9ad29a" },
        { name: "Margaret Hamilton", what: "Software engineer", color: "#82aaff" }]

    component Portrait: Rectangle {
        property string name
        implicitWidth: 44
        implicitHeight: 44
        radius: width / 2
        Label {
            anchors.centerIn: parent
            text: parent.name.split(" ").map(w => w[0]).join("")
            color: "white"
            font.bold: true
            font.pixelSize: parent.width * 0.36
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        ColumnLayout {
            visible: page.wide || page.chosen < 0
            Layout.fillWidth: !page.wide
            Layout.preferredWidth: 300
            Layout.maximumWidth: page.wide ? 300 : Infinity

            TextField {
                id: search
                Layout.fillWidth: true
                Layout.margins: 16
                Layout.bottomMargin: 4
                placeholderText: qsTr("Search")
            }
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: page.people.filter(p => (p.name + p.what).toLowerCase().includes(search.text.toLowerCase()))
                delegate: ItemDelegate {
                    id: person
                    required property var modelData
                    width: ListView.view.width
                    highlighted: page.wide && page.people.indexOf(modelData) === page.chosen
                    contentItem: RowLayout {
                        spacing: 12
                        Portrait { name: person.modelData.name; color: person.modelData.color }
                        Column {
                            Layout.fillWidth: true
                            Label { text: person.modelData.name; font.bold: true }
                            Label { text: person.modelData.what; opacity: 0.6 }
                        }
                    }
                    onClicked: page.chosen = page.people.indexOf(modelData)
                }
            }
        }

        Pane {
            id: details
            readonly property var person: page.people[page.chosen] ?? null
            visible: page.wide || person
            Layout.fillWidth: true
            Layout.fillHeight: true

            Button {
                visible: !page.wide
                text: qsTr("‹ Back")
                flat: true
                onClicked: page.chosen = -1
            }
            Column {
                anchors.centerIn: parent
                spacing: 12
                visible: !!details.person
                Portrait {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 120
                    height: 120
                    name: details.person?.name ?? ""
                    color: details.person?.color ?? "gray"
                }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: details.person?.name ?? ""; font.pixelSize: 24; font.bold: true }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: details.person?.what ?? ""; opacity: 0.6 }
            }
            Label { anchors.centerIn: parent; visible: !details.person; text: qsTr("Choose someone"); opacity: 0.6 }
        }
    }
}
