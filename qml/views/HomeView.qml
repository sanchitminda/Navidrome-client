// qml/views/HomeView.qml — recently added albums.
import QtQuick
import QtQuick.Layouts
import NavPlayer 1.0

Item {
    Column {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14
        Text {
            text: qsTr("Recently added")
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontPxXl
        }
        AlbumGrid {
            width: parent.width
            height: parent.height - 60
        }
    }
    Component.onCompleted: Library.loadAlbums("newest", 100)
}
