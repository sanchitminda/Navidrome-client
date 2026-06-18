// qml/visualizers/VisualizerHost.qml — picks one based on Settings.visualizer.
import QtQuick
import NavPlayer 1.0

Item {
    id: host
    Loader {
        anchors.fill: parent
        sourceComponent: {
            switch (Settings.visualizer) {
                case "Waveform": return waveCmp
                case "Radial":   return radialCmp
                case "Shader":   return shaderCmp
                case "Bars":
                default:         return barsCmp
            }
        }
    }
    Component { id: barsCmp;   BarsVisualizer   {} }
    Component { id: waveCmp;   WaveformVisualizer {} }
    Component { id: radialCmp; RadialVisualizer {} }
    Component { id: shaderCmp; ShaderVisualizer {} }
}
