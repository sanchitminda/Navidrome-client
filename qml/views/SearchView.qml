// qml/views/SearchView.qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import NavPlayer 1.0

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        TextField {
            id: query
            placeholderText: qsTr("Search artists, albums, tracks…")
            Layout.fillWidth: true
            font.pixelSize: Theme.fontPxLg
            onAccepted: Search.search(text)
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: Search
            spacing: 4
            clip: true
            delegate: Rectangle {
                width: list.width
                height: 50
                radius: Theme.radiusSmall
                color: ma.containsMouse ? Theme.bgElevated : "transparent"
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    spacing: 12
                    Cover { Layout.preferredWidth: 40; Layout.preferredHeight: 40
                             coverArtId: model.coverArtId || "" }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text { text: model.title; color: Theme.text
                                font.pixelSize: Theme.fontPx
                                elide: Text.ElideRight; Layout.fillWidth: true }
                        Text { text: model.subtitle; color: Theme.textMuted
                                font.pixelSize: Theme.fontPx - 2
                                elide: Text.ElideRight; Layout.fillWidth: true }
                    }
                    Text {
                        text: model.kind
                        color: Theme.accent
                        font.pixelSize: Theme.fontPx - 2
                    }
                }
                MouseArea {
                    id: ma; anchors.fill: parent; hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (model.kind === "album")  Library.loadAlbum(model.itemId)
                        else if (model.kind === "artist") Library.loadArtist(model.itemId)
                    }
                }
            }
        }
    }
}
