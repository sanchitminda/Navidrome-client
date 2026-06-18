// qml/MiniPlayer.qml — frameless, always-on-top, draggable overlay.
// 360x120, hidden by default; toggled from the tray or main window.

import QtQuick
import QtQuick.Layouts
import QtQuick.Window
import NavPlayer 1.0

Window {
    id: mw
    width: 360
    height: 120
    visible: false
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    color: "transparent"

    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: Theme.bgElevated
        border.color: Theme.border
        border.width: 1

        // Drag handle — top half
        MouseArea {
            id: drag
            anchors.left: parent.left; anchors.right: parent.right
            anchors.top: parent.top
            height: 40
            property real px: 0
            property real py: 0
            onPressed: function(m) { px = m.screenX - mw.x; py = m.screenY - mw.y }
            onPositionChanged: function(m) {
                if (pressed) { mw.x = m.screenX - px; mw.y = m.screenY - py }
            }
            cursorShape: Qt.SizeAllCursor
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: 10
            color: "transparent"

            RowLayout {
                anchors.fill: parent
                spacing: 12

                Cover { Layout.preferredWidth: 76; Layout.preferredHeight: 76
                         coverArtId: Audio.currentCoverArtId }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Text {
                        text: Audio.currentTrackTitle || "—"
                        color: Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontPx
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: Audio.currentTrackArtist
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontPx - 2
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    RowLayout {
                        spacing: 8
                        IconBtn { text: "⏮"; onClicked: Audio.previous() }
                        IconBtn {
                            text: Audio.state === 1 ? "❚❚" : "▶"
                            onClicked: Audio.togglePlayPause()
                        }
                        IconBtn { text: "⏭"; onClicked: Audio.next() }
                        IconBtn { text: "✕"; onClicked: mw.hide() }
                    }
                }
            }
        }
    }

    // Inline button helper kept private to MiniPlayer.qml.
    component IconBtn : Rectangle {
        property string text: ""
        signal clicked()
        width: 30; height: 30; radius: Theme.radiusSmall
        color: ma.containsMouse ? Theme.accent : Theme.bgPanel
        Behavior on color { ColorAnimation { duration: Theme.transitionMs } }
        Text { anchors.centerIn: parent; text: parent.text; color: Theme.text }
        MouseArea {
            id: ma; anchors.fill: parent; hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: parent.clicked()
        }
    }
}
