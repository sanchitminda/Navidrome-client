// qml/visualizers/BarsVisualizer.qml — log-spaced FFT bars with peak caps.
import QtQuick
import NavPlayer 1.0

Canvas {
    id: cv
    property var peaks: []        // peak-cap value per bin
    Connections {
        target: Fft
        function onUpdated() { cv.requestPaint() }
    }
    onPaint: {
        var ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        var bins = Fft.magnitudes
        var n = bins.length
        if (peaks.length !== n) peaks = new Array(n).fill(0)
        var w = width / n
        for (var i = 0; i < n; ++i) {
            var v = bins[i]
            peaks[i] = Math.max(v, peaks[i] * 0.92)   // gravity-decayed peak
            var h = v * height
            var ph = peaks[i] * height
            // bar
            var grad = ctx.createLinearGradient(0, height, 0, 0)
            grad.addColorStop(0, Theme.vizPrimary)
            grad.addColorStop(1, Theme.vizSecondary)
            ctx.fillStyle = grad
            ctx.fillRect(i * w + 1, height - h, w - 2, h)
            // peak cap
            ctx.fillStyle = Theme.text
            ctx.fillRect(i * w + 1, height - ph - 2, w - 2, 2)
        }
    }
}
