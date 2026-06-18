// qml/components/TrackList.qml — list of tracks; click plays.
import QtQuick
import QtQuick.Layouts
import NavPlayer 1.0

ListView {
    id: list
    property var tracks: []
    clip: true
    spacing: 2
    model: tracks
    delegate: Rectangle {
        width: list.width
        height: 40
        color: ma.containsMouse ? Theme.bgElevated : "transparent"
        radius: Theme.radiusSmall
        Behavior on color { ColorAnimation { duration: Theme.transitionMs } }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 12
            spacing: 12
            Text {
                Layout.preferredWidth: 32
                text: (modelData.trackNo || index + 1)
                color: Theme.textMuted
                font.pixelSize: Theme.fontPx - 1
            }
            Text {
                Layout.fillWidth: true
                text: modelData.title
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontPx
                elide: Text.ElideRight
            }
            Text {
                Layout.preferredWidth: 60
                horizontalAlignment: Text.AlignRight
                text: {
                    var s = modelData.duration || 0
                    var m = Math.floor(s / 60)
                    s = s - m * 60
                    return m + ":" + (s < 10 ? "0" : "") + s
                }
                color: Theme.textMuted
                font.pixelSize: Theme.fontPx - 2
            }
        }

        MouseArea {
            id: ma
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onDoubleClicked: {
                Queue.replaceFromVariant(list.tracks, index)
                Audio.playTrackFromVariant(modelData)
            }
        }
    }
}
