// qml/views/AlbumsView.qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import NavPlayer 1.0

Item {
    Column {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14
        RowLayout {
            spacing: 10
            Text { text: qsTr("Albums"); color: Theme.text; font.pixelSize: Theme.fontPxXl
                    font.family: Theme.fontFamily }
            Item { Layout.fillWidth: true }
            ComboBox {
                model: ["newest", "recent", "frequent", "highest", "alphabeticalByName", "random"]
                onActivated: Library.loadAlbums(currentText, 100)
            }
        }
        AlbumGrid { width: parent.width; height: parent.height - 60 }
    }
    Component.onCompleted: Library.loadAlbums("newest", 100)
}
