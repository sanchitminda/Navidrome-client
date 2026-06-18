// qml/visualizers/RadialVisualizer.qml — FFT bins around a circle, mirrored.
import QtQuick
import NavPlayer 1.0

Canvas {
    id: cv
    Connections { target: Fft; function onUpdated() { cv.requestPaint() } }
    onPaint: {
        var ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        var bins = Fft.magnitudes
        var n = bins.length
        if (n === 0) return
        var cx = width / 2, cy = height / 2
        var r0 = Math.min(width, height) * 0.20
        var rMax = Math.min(width, height) * 0.48
        ctx.strokeStyle = Theme.vizPrimary
        ctx.lineWidth = 2
        ctx.beginPath()
        for (var side = 0; side < 2; ++side) {
            for (var i = 0; i < n; ++i) {
                var v = bins[i]
                var ang = (side === 0 ? -Math.PI/2 + Math.PI * i / n
                                       : -Math.PI/2 - Math.PI * i / n)
                var r = r0 + v * (rMax - r0)
                var x = cx + Math.cos(ang) * r
                var y = cy + Math.sin(ang) * r
                if (side === 0 && i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
            }
        }
        ctx.closePath()
        ctx.stroke()
    }
}
