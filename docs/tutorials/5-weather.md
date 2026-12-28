# Tutorial 5: the weather

*About 30 minutes. After [tutorial 3](3-task-list.md). For the last steps you need the internet.*

A page that asks a server. The order of the work is what matters here: first the page with made-up data, so that you can
design it in peace, then the real thing, then what can go wrong.

<!-- samples: 5 Weather -->

<img src="../pictures/t5-end.png" width="300" alt="The weather in London">

The data comes from [Open-Meteo](https://open-meteo.com), which needs no account for non-commercial use. It wants to be named,
so the page does that.

## 1. What a server would say

Look at the answer before you design for it. Open this address in a browser:

    https://api.open-meteo.com/v1/forecast?latitude=51.51&longitude=-0.13&current=temperature_2m,weather_code&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto

It's one object in JSON, which is the way JavaScript writes objects, so it can go straight into QML. Make a folder
`Weather` and in it `Example.qml`, with a shortened answer:

<!-- file: Example.qml -->
```qml
pragma Singleton
import QtQuick

QtObject {
    readonly property var answer: ({
        current: { temperature_2m: 7.4, weather_code: 3 },
        daily: {
            time: ["2027-01-04", "2027-01-05", "2027-01-06", "2027-01-07", "2027-01-08"],
            weather_code: [3, 61, 0, 2, 71],
            temperature_2m_max: [8.1, 9.6, 5.2, 4.8, 1.1],
            temperature_2m_min: [3.9, 5.0, -0.4, 0.3, -2.7]
        }
    })
}
```

The parentheses around `{ … }` are needed: without them, QML would take the brace for the beginning of a function.

## 2. What the numbers mean

The weather is a number, from a list that weather services share. A file with functions translates it. Facet makes only
QML files, so this is one as well: `Sky.qml`.

<!-- file: Sky.qml -->
```qml
pragma Singleton
import QtQuick

QtObject {
    function sign(code) {
        if (code === 0) return "☀️"
        if (code <= 2) return "🌤️"
        if (code === 3) return "☁️"
        if (code <= 48) return "🌫️"
        if (code <= 67 || (code >= 80 && code <= 82)) return "🌧️"
        if (code <= 86) return "❄️"
        return "⛈️"
    }
    function word(code) {
        if (code === 0) return "Clear"
        if (code <= 2) return "Some clouds"
        if (code === 3) return "Cloudy"
        if (code <= 48) return "Fog"
        if (code <= 67 || (code >= 80 && code <= 82)) return "Rain"
        if (code <= 86) return "Snow"
        return "Thunderstorm"
    }
}
```

## 3. The page

`Main.qml`, with the example for now:

<!-- file: Main.qml -->
```qml
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: page
    property var weather: Example.answer
    property string place: "London"
    width: 390
    height: 844
    Material.theme: Material.Dark
    gradient: Gradient {
        GradientStop { position: 0; color: "#1b3b5a" }
        GradientStop { position: 1; color: "#4a7fa5" }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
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
}
```
<!-- picture: t5-end.png 390x720 -->

An empty `Item` with `Layout.fillHeight: true` is a spring: it takes all the room that's left, and so pushes the days to the
bottom.

Take your time with the look. Change numbers in `Example.qml` as well: does it hold up with -12 degrees, or with
"Thunderstorm"? That's hard to find out with real weather.

## 4. Ask the server

`Forecast.qml` is an object without a look that gets the answer. Its core is what the toolbox writes for *Load from the web*, in
*Logic and data*.

<!-- file: Forecast.qml -->
```qml
import QtQuick

QtObject {
    id: forecast
    property real latitude: 51.51
    property real longitude: -0.13
    property var answer: null
    property bool loading: false
    property string problem

    function load() {
        const request = new XMLHttpRequest()
        loading = true
        problem = ""
        request.onload = () => {
            forecast.loading = false
            if (request.status === 200)
                forecast.answer = JSON.parse(request.responseText)
            else
                forecast.problem = "The server said " + request.status
        }
        request.onerror = () => {
            forecast.loading = false
            forecast.problem = "No connection"
        }
        request.open("GET", "https://api.open-meteo.com/v1/forecast?latitude=" + latitude + "&longitude=" + longitude
                     + "&current=temperature_2m,weather_code&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=5")
        request.send()
    }
}
```

The answer takes a while, so `load` doesn't return it. It returns at once, and `onload` runs when the answer is there.

Use it in `Main.qml`, above the layout:

<!-- change Main.qml: before "    ColumnLayout {" -->
```qml
    Forecast { id: forecast }
    Component.onCompleted: Qt.callLater(() => { if (!forecast.answer) forecast.load() })

```

And let the page show its answer. The example stays, as what is shown until there is one:

<!-- change Main.qml: replace "property var weather: Example.answer" -->
```qml
    readonly property var weather: forecast.answer ?? Example.answer
```

`a ?? b` is a, unless that is nothing: then it's b.

The rest of that line matters in Facet. Your page starts again with each edit and then gets back what it had, and that
includes `answer`. But `Component.onCompleted` runs *before* it gets it back. `Qt.callLater` waits for a moment, and by then the
`if` can see whether there's an answer already. So the server isn't asked with every letter you type.

## 5. Loading, and no connection

The example isn't the weather, and must not look like it. While there's no answer the page is to be empty, and say why.
Give the layout one more line:

<!-- change Main.qml: after "anchors.margins: 24" -->
```qml
        visible: forecast.answer !== null
```

And below the whole layout, what's there instead:

<!-- change Main.qml: after block "    ColumnLayout {" -->
```qml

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
```

To see the page without a connection you don't have to pull a plug: write `localhost` instead of `api.open-meteo.com` in
`Forecast.qml` for a moment. That's your own device, which has no such server. Then choose *Start Again* in the *Preview*
menu, because the preview has kept its answer. With a real network that's down, it can take half a minute until
`onerror` is called. That's what the `BusyIndicator` is for.

To design with the example again later, without a connection, write `property var answer: Example.answer` in `Forecast.qml`
for as long as you need it, and choose *Start Again*.

## 6. Another place

<!-- change Main.qml: replace "property string place" -->
```qml
    property int chosen: 0
    readonly property var places: [
        { name: "London", latitude: 51.51, longitude: -0.13 },
        { name: "New York", latitude: 40.71, longitude: -74.01 },
        { name: "Tokyo", latitude: 35.68, longitude: 139.69 }
    ]
    readonly property string place: places[chosen].name
```
<!-- change Main.qml: replace "Forecast { id: forecast }" -->
```qml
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
```

A tap goes on to the next place. `%` is the remainder of a division, which makes it begin again after the last.

## Try it yourself

- Draw the days' temperatures as bars, as a weather app does. [Tutorial 6](6-thermostat.md) has the drawing.
- Ask again when the page comes back to the front: `Application.state`.
- Let people look for a place. Open-Meteo has
  [another address](https://open-meteo.com/en/docs/geocoding-api) for that.

**Next:** [a thermostat](6-thermostat.md), about drawing and moving things.
