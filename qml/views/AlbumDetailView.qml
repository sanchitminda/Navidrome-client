// qml/views/AlbumDetailView.qml
import QtQuick
import QtQuick.Layouts
import NavPlayer 1.0

Item {
    id: view
    property string albumId: ""
    property var    tracks: []
    property string title: ""
    property string artist: ""
    property string coverArtId: ""

    Connections {
        target: Library
        function onAlbumLoaded(id) {
            if (id === view.albumId) view.tracks = Library.tracksFor(id)
        }
    }
    Component.onCompleted: Library.loadAlbum(albumId)

    RowLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 18
        ColumnLayout {
            Layout.preferredWidth: 260
            Cover { Layout.preferredWidth: 260; Layout.preferredHeight: 260
                     coverArtId: view.coverArtId }
            Text { text: view.title; color: Theme.text; font.pixelSize: Theme.fontPxLg
                    elide: Text.ElideRight; Layout.fillWidth: true }
            Text { text: view.artist; color: Theme.textMuted
                    elide: Text.ElideRight; Layout.fillWidth: true }
        }
        TrackList { tracks: view.tracks; Layout.fillWidth: true; Layout.fillHeight: true }
    }
}
