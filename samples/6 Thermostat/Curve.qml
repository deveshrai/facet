import QtQuick

Canvas {
    id: curve
    property list<real> values: [19, 18.5, 18, 17.8, 18.2, 19.5, 21, 21.4, 21.2, 20.8, 21, 21.6, 22, 21.7, 20.5, 19.6]
    property color color: "#ffb14c"
    implicitWidth: 340
    implicitHeight: 140

    onValuesChanged: requestPaint()
    onColorChanged: requestPaint()
    onPaint: {
        const c = getContext("2d")
        c.reset()
        if (values.length < 2)
            return
        const low = Math.min(...values) - 0.5, high = Math.max(...values) + 0.5
        const x = i => i * width / (values.length - 1)
        const y = i => height - 4 - (values[i] - low) / (high - low) * (height - 8)

        c.beginPath()
        c.moveTo(x(0), y(0))
        for (let i = 1; i < values.length; ++i) { // from middle to middle, so that it has no corners
            const mx = (x(i - 1) + x(i)) / 2
            c.bezierCurveTo(mx, y(i - 1), mx, y(i), x(i), y(i))
        }
        c.strokeStyle = color
        c.lineWidth = 3
        c.stroke()

        c.lineTo(width, height)
        c.lineTo(0, height)
        c.closePath()
        const fill = c.createLinearGradient(0, 0, 0, height)
        fill.addColorStop(0, Qt.alpha(color, 0.35))
        fill.addColorStop(1, Qt.alpha(color, 0))
        c.fillStyle = fill
        c.fill()
    }
}
