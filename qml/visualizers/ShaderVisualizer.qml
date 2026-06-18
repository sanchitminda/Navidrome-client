// qml/visualizers/ShaderVisualizer.qml — GLSL fragment shader fed by FFT
// energies. Loads the active shader from resources/shaders/.

import QtQuick
import NavPlayer 1.0

ShaderEffect {
    id: fx
    property real bass:   Fft.bassEnergy
    property real mid:    Fft.midEnergy
    property real treble: Fft.trebleEnergy
    property real rms:    Fft.rms
    property real time:   0
    property color colorPrimary:   Theme.vizPrimary
    property color colorSecondary: Theme.vizSecondary

    NumberAnimation on time {
        from: 0; to: 6.2831853
        duration: 5000
        loops: Animation.Infinite
        running: true
    }

    fragmentShader: "qrc:/shaders/resources/shaders/nebula.frag.qsb"
}
