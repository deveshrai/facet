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
