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
