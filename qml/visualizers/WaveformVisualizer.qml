// qml/visualizers/WaveformVisualizer.qml — time-domain stroke with bezier
// smoothing.
import QtQuick
import NavPlayer 1.0

Canvas {
    id: cv
    Connections { target: Fft; function onUpdated() { cv.requestPaint() } }
    onPaint: {
        var ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        var w = Fft.waveform
        if (w.length < 2) return
        ctx.strokeStyle = Theme.vizPrimary
        ctx.lineWidth   = 2
        ctx.beginPath()
        for (var i = 0; i < w.length; ++i) {
            var x = i * width / (w.length - 1)
            var y = height/2 + w[i] * (height/2 - 2)
            if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
        }
        ctx.stroke()
    }
}
