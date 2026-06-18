// qml/components/PlayerBar.qml — the core transport controls used by both
// the main NowPlayingBar and SettingsView previews.

import QtQuick
import QtQuick.Layouts
import NavPlayer 1.0

RowLayout {
    spacing: 8

    component IconBtn : Rectangle {
        property string label: ""
        signal clicked()
        width: 36; height: 36; radius: Theme.radiusSmall
        color: ma.containsMouse ? Theme.accent : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.transitionMs } }
        Text { anchors.centerIn: parent; text: parent.label; color: Theme.text
                font.pixelSize: 16 }
        MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true
                     cursorShape: Qt.PointingHandCursor
                     onClicked: parent.clicked() }
    }

    IconBtn { label: "⏮"; onClicked: Audio.previous() }
    IconBtn {
        label: Audio.state === 1 ? "❚❚" : "▶"
        onClicked: Audio.togglePlayPause()
    }
    IconBtn { label: "⏭"; onClicked: Audio.next() }
    IconBtn { label: "■";  onClicked: Audio.stop() }
}
