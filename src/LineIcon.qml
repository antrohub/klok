import QtQuick

// Minimalist monochrome thin-stroke icon renderer matching Lucide/aflipclock geometry.
Canvas {
    id: icon

    property string name: "clock"
    property color color: "#d4d4d8"
    property real strokeWidth: 1.7

    implicitWidth: 20
    implicitHeight: 20
    width: implicitWidth
    height: implicitHeight
    antialiasing: true
    renderStrategy: Canvas.Cooperative

    onNameChanged: requestPaint()
    onColorChanged: requestPaint()
    onStrokeWidthChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        var ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)

        var s = Math.min(width, height) / 24.0
        ctx.save()
        ctx.translate((width - 24.0 * s) / 2.0, (height - 24.0 * s) / 2.0)
        ctx.scale(s, s)
        ctx.strokeStyle = icon.color
        ctx.fillStyle = icon.color
        ctx.lineWidth = icon.strokeWidth
        ctx.lineCap = "round"
        ctx.lineJoin = "round"

        if (name === "sun") {
            ctx.beginPath()
            ctx.arc(12, 12, 4, 0, Math.PI * 2)
            ctx.stroke()
            var rays = [
                [12, 2, 12, 4.5], [12, 19.5, 12, 22],
                [2, 12, 4.5, 12], [19.5, 12, 22, 12],
                [4.9, 4.9, 6.7, 6.7], [17.3, 17.3, 19.1, 19.1],
                [19.1, 4.9, 17.3, 6.7], [6.7, 17.3, 4.9, 19.1]
            ]
            ctx.beginPath()
            for (var i = 0; i < rays.length; i++) {
                ctx.moveTo(rays[i][0], rays[i][1])
                ctx.lineTo(rays[i][2], rays[i][3])
            }
            ctx.stroke()
        } else if (name === "moon") {
            ctx.beginPath()
            ctx.moveTo(20.5, 14.5)
            ctx.arc(12, 12, 8.5, 0.28, Math.PI * 1.48, false)
            ctx.quadraticCurveTo(11.5, 13.0, 20.5, 14.5)
            ctx.closePath()
            ctx.stroke()
        } else if (name === "globe") {
            ctx.beginPath()
            ctx.arc(12, 12, 9, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(3.2, 12)
            ctx.lineTo(20.8, 12)
            ctx.stroke()
            ctx.beginPath()
            ctx.ellipse(8.2, 3, 7.6, 18)
            ctx.stroke()
        } else if (name === "help") {
            ctx.beginPath()
            ctx.arc(12, 12, 9, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(9.3, 9.2)
            ctx.bezierCurveTo(9.3, 7.3, 14.7, 7.3, 14.7, 9.6)
            ctx.bezierCurveTo(14.7, 11.4, 12.0, 11.7, 12.0, 13.6)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(12, 16.8, 0.9, 0, Math.PI * 2)
            ctx.fill()
        } else if (name === "fullscreen") {
            ctx.beginPath()
            // Top-left
            ctx.moveTo(4, 9); ctx.lineTo(4, 4); ctx.lineTo(9, 4)
            // Top-right
            ctx.moveTo(15, 4); ctx.lineTo(20, 4); ctx.lineTo(20, 9)
            // Bottom-right
            ctx.moveTo(20, 15); ctx.lineTo(20, 20); ctx.lineTo(15, 20)
            // Bottom-left
            ctx.moveTo(9, 20); ctx.lineTo(4, 20); ctx.lineTo(4, 15)
            ctx.stroke()
        } else if (name === "exit-fullscreen") {
            ctx.beginPath()
            ctx.moveTo(9, 4); ctx.lineTo(9, 9); ctx.lineTo(4, 9)
            ctx.moveTo(20, 9); ctx.lineTo(15, 9); ctx.lineTo(15, 4)
            ctx.moveTo(15, 20); ctx.lineTo(15, 15); ctx.lineTo(20, 15)
            ctx.moveTo(4, 15); ctx.lineTo(9, 15); ctx.lineTo(9, 20)
            ctx.stroke()
        } else if (name === "clock") {
            ctx.beginPath()
            ctx.arc(12, 12, 9, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(12, 7.2)
            ctx.lineTo(12, 12)
            ctx.lineTo(15.6, 14.0)
            ctx.stroke()
        } else if (name === "timer") {
            ctx.beginPath()
            ctx.moveTo(9.5, 3); ctx.lineTo(14.5, 3)
            ctx.moveTo(12, 3); ctx.lineTo(12, 6)
            ctx.moveTo(17.5, 7.5); ctx.lineTo(19.2, 5.8)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(12, 13.5, 7.5, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(12, 13.5)
            ctx.lineTo(15.2, 10.3)
            ctx.stroke()
        } else if (name === "alarm") {
            ctx.beginPath()
            ctx.arc(12, 13, 7.5, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(12, 9.2); ctx.lineTo(12, 13); ctx.lineTo(14.6, 14.5)
            ctx.stroke()
            // Top bells
            ctx.beginPath()
            ctx.moveTo(4.2, 6.8); ctx.lineTo(7.4, 4.0)
            ctx.moveTo(19.8, 6.8); ctx.lineTo(16.6, 4.0)
            // Bottom feet
            ctx.moveTo(6.2, 19.2); ctx.lineTo(4.8, 21.0)
            ctx.moveTo(17.8, 19.2); ctx.lineTo(19.2, 21.0)
            ctx.stroke()
        } else if (name === "play") {
            ctx.beginPath()
            ctx.moveTo(7.5, 5.5)
            ctx.lineTo(18.5, 12)
            ctx.lineTo(7.5, 18.5)
            ctx.closePath()
            ctx.stroke()
        } else if (name === "pause") {
            ctx.beginPath()
            ctx.moveTo(8.5, 6); ctx.lineTo(8.5, 18)
            ctx.moveTo(15.5, 6); ctx.lineTo(15.5, 18)
            ctx.stroke()
        } else if (name === "reset") {
            ctx.beginPath()
            ctx.arc(12, 12, 7.5, -Math.PI * 0.72, Math.PI * 1.05, false)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(5.0, 5.8); ctx.lineTo(5.6, 9.8); ctx.lineTo(9.6, 9.0)
            ctx.stroke()
        } else if (name === "plus") {
            ctx.beginPath()
            ctx.moveTo(12, 5); ctx.lineTo(12, 19)
            ctx.moveTo(5, 12); ctx.lineTo(19, 12)
            ctx.stroke()
        } else if (name === "trash") {
            ctx.beginPath()
            ctx.moveTo(4.5, 7); ctx.lineTo(19.5, 7)
            ctx.moveTo(9, 7); ctx.lineTo(9, 4.8); ctx.lineTo(15, 4.8); ctx.lineTo(15, 7)
            ctx.moveTo(6.5, 7); ctx.lineTo(7.5, 19.5); ctx.lineTo(16.5, 19.5); ctx.lineTo(17.5, 7)
            ctx.moveTo(10, 11); ctx.lineTo(10, 16)
            ctx.moveTo(14, 11); ctx.lineTo(14, 16)
            ctx.stroke()
        } else if (name === "bell") {
            ctx.beginPath()
            ctx.moveTo(18, 16)
            ctx.lineTo(6, 16)
            ctx.quadraticCurveTo(7.5, 14, 7.5, 10)
            ctx.arc(12, 10, 4.5, Math.PI, 0, false)
            ctx.quadraticCurveTo(16.5, 14, 18, 16)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(12, 18.5, 1.5, 0, Math.PI, false)
            ctx.stroke()
        } else if (name === "close") {
            ctx.beginPath()
            ctx.moveTo(6, 6); ctx.lineTo(18, 18)
            ctx.moveTo(18, 6); ctx.lineTo(6, 18)
            ctx.stroke()
        }
        ctx.restore()
    }
}
