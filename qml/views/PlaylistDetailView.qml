// qml/views/PlaylistDetailView.qml
import QtQuick
import NavPlayer 1.0

Item {
    property string playlistId: ""
    property var tracks: []
    Connections {
        target: Playlists
        function onPlaylistLoaded(id) {
            if (id === playlistId) tracks = Playlists.tracksFor(id)
        }
    }
    Component.onCompleted: Playlists.loadPlaylist(playlistId)

    TrackList {
        anchors.fill: parent
        anchors.margins: 18
        tracks: parent.tracks
    }
}
