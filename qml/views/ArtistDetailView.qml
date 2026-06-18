// qml/views/ArtistDetailView.qml
import QtQuick
import NavPlayer 1.0

Item {
    property string artistId: ""
    Component.onCompleted: Library.loadArtist(artistId)
    Column {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14
        Text { text: qsTr("Artist"); color: Theme.text; font.pixelSize: Theme.fontPxXl
                font.family: Theme.fontFamily }
        AlbumGrid { width: parent.width; height: parent.height - 60 }
    }
}
