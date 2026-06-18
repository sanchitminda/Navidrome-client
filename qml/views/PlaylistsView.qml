// qml/views/PlaylistsView.qml
import QtQuick
import QtQuick.Layouts
import NavPlayer 1.0

Item {
    Column {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14
        Text { text: qsTr("Playlists"); color: Theme.text
                font.pixelSize: Theme.fontPxXl; font.family: Theme.fontFamily }
        ListView {
            id: list
            width: parent.width
            height: parent.height - 60
            model: Playlists
            spacing: 4
            clip: true
            delegate: Rectangle {
                width: list.width
                height: 56
                radius: Theme.radiusSmall
                color: ma.containsMouse ? Theme.bgElevated : "transparent"
                Behavior on color { ColorAnimation { duration: Theme.transitionMs } }
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 12
                    Cover { Layout.preferredWidth: 44; Layout.preferredHeight: 44
                             coverArtId: model.coverArtId || "" }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: model.name; color: Theme.text
                                font.pixelSize: Theme.fontPx
                                Layout.fillWidth: true; elide: Text.ElideRight }
                        Text { text: model.songCount + qsTr(" songs · ") + model.owner
                                color: Theme.textMuted
                                font.pixelSize: Theme.fontPx - 2
                                Layout.fillWidth: true; elide: Text.ElideRight }
                    }
                }
                MouseArea {
                    id: ma; anchors.fill: parent; hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Playlists.loadPlaylist(model.itemId)
                }
            }
        }
    }
    Component.onCompleted: Playlists.loadPlaylists()
}
