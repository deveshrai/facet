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
