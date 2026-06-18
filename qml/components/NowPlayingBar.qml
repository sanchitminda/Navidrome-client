// qml/components/NowPlayingBar.qml — the always-visible footer.

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import NavPlayer 1.0

Rectangle {
    color: Theme.bgElevated
    border.color: Theme.border
    border.width: 1

    function fmtTime(ms) {
        var s = Math.floor(ms / 1000)
        var m = Math.floor(s / 60)
        s = s - m*60
        return m + ":" + (s < 10 ? "0" : "") + s
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 14

        Cover {
            Layout.preferredWidth: 72; Layout.preferredHeight: 72
            coverArtId: Audio.currentCoverArtId
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Text {
                text: Audio.currentTrackTitle.length ? Audio.currentTrackTitle : qsTr("Nothing playing")
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontPx + 2
                elide: Text.ElideRight; Layout.fillWidth: true
            }
            Text {
                text: Audio.currentTrackArtist
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontPx - 1
                elide: Text.ElideRight; Layout.fillWidth: true
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text { text: parent.parent.parent.parent.fmtTime(Audio.position); color: Theme.textMuted
                       font.pixelSize: Theme.fontPx - 2 }
                Slider {
                    id: scrub
                    Layout.fillWidth: true
                    from: 0; to: Audio.duration; value: Audio.position
                    onMoved: Audio.seek(value)
                }
                Text { text: parent.parent.parent.parent.fmtTime(Audio.duration); color: Theme.textMuted
                       font.pixelSize: Theme.fontPx - 2 }
            }
        }

        // Visualizer ribbon — sized inside the now-playing bar.
        VisualizerHost {
            Layout.preferredWidth: 220; Layout.preferredHeight: 72
        }

        PlayerBar {}

        // Volume + EQ shortcut
        ColumnLayout {
            spacing: 4
            RowLayout {
                spacing: 4
                Text { text: "🔊"; color: Theme.textMuted }
                Slider {
                    Layout.preferredWidth: 110
                    from: 0; to: 1
                    value: Audio.volume
                    onMoved: Audio.volume = value
                }
            }
            Rectangle {
                Layout.preferredWidth: 110; Layout.preferredHeight: 26
                radius: Theme.radiusSmall
                color: ma.containsMouse ? Theme.accent : Theme.bgPanel
                Behavior on color { ColorAnimation { duration: Theme.transitionMs } }
                Text { anchors.centerIn: parent; text: qsTr("EQ"); color: Theme.text }
                MouseArea {
                    id: ma; anchors.fill: parent; hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: eqDialog.open()
                }
            }
        }
    }

    // Inline EQ panel popup
    Dialog {
        id: eqDialog
        modal: false
        anchors.centerIn: parent
        width: 720; height: 460
        background: Rectangle { color: Theme.bgPanel; radius: Theme.radius
                                 border.color: Theme.border }
        title: qsTr("Equalizer")
        contentItem: EqPanel { anchors.margins: 12 }
    }
}
