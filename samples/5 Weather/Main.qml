import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: page
    readonly property var weather: forecast.answer ?? Example.answer
    property int chosen: 0
    readonly property var places: [
        { name: "London", latitude: 51.51, longitude: -0.13 },
        { name: "New York", latitude: 40.71, longitude: -74.01 },
        { name: "Tokyo", latitude: 35.68, longitude: 139.69 }
    ]
    readonly property string place: places[chosen].name
    width: 390
    height: 844
    Material.theme: Material.Dark
    gradient: Gradient {
        GradientStop { position: 0; color: "#1b3b5a" }
        GradientStop { position: 1; color: "#4a7fa5" }
    }

    Forecast {
        id: forecast
        latitude: page.places[page.chosen].latitude
        longitude: page.places[page.chosen].longitude
    }
    TapHandler {
        onTapped: {
            page.chosen = (page.chosen + 1) % page.places.length
            forecast.answer = null
            forecast.load()
        }
    }
    Component.onCompleted: Qt.callLater(() => { if (!forecast.answer) forecast.load() })

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        visible: forecast.answer !== null
        spacing: 4

        Label { text: page.place; font.pixelSize: 28; Layout.alignment: Qt.AlignHCenter; Layout.topMargin: 24 }
        Label { text: Sky.sign(page.weather.current.weather_code); font.pixelSize: 96; Layout.alignment: Qt.AlignHCenter }
        Label { text: Math.round(page.weather.current.temperature_2m) + "°"; font.pixelSize: 72; font.weight: Font.Light; Layout.alignment: Qt.AlignHCenter }
        Label { text: Sky.word(page.weather.current.weather_code); font.pixelSize: 18; opacity: 0.8; Layout.alignment: Qt.AlignHCenter }

        Item { Layout.fillHeight: true }

        Repeater {
            model: page.weather.daily.time.length
            RowLayout {
                id: day
                required property int index
                readonly property var daily: page.weather.daily
                Layout.fillWidth: true
                Layout.preferredHeight: 40

                Label {
                    text: new Date(day.daily.time[day.index] + "T12:00").toLocaleDateString(Qt.locale("en_US"), "dddd")
                    font.pixelSize: 16
                    Layout.fillWidth: true
                }
                Label { text: Sky.sign(day.daily.weather_code[day.index]); font.pixelSize: 22 }
                Label {
                    text: Math.round(day.daily.temperature_2m_min[day.index]) + "° / " + Math.round(day.daily.temperature_2m_max[day.index]) + "°"
                    font.pixelSize: 16
                    horizontalAlignment: Text.AlignRight
                    Layout.preferredWidth: 90
                }
            }
        }
        Label { text: "Weather data by Open-Meteo.com"; font.pixelSize: 11; opacity: 0.6; Layout.alignment: Qt.AlignHCenter; Layout.topMargin: 12 }
    }

    Column {
        anchors.centerIn: parent
        spacing: 16
        visible: forecast.answer === null

        BusyIndicator {
            anchors.horizontalCenter: parent.horizontalCenter
            running: forecast.loading
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: forecast.problem
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: forecast.problem !== ""
            text: "Try again"
            onClicked: forecast.load()
        }
    }
}
