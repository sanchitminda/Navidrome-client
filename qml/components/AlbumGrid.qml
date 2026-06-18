// qml/components/AlbumGrid.qml — flow grid of album cards driven by Library model.

import QtQuick
import QtQuick.Controls.Basic
import NavPlayer 1.0

GridView {
    id: grid
    cellWidth: 200; cellHeight: 240
    model: Library
    clip: true

    delegate: Item {
        width: grid.cellWidth - 12
        height: grid.cellHeight - 12

        Rectangle {
            anchors.fill: parent
            anchors.margins: 6
            radius: Theme.radius
            color: Theme.bgElevated
            border.color: hovered ? Theme.accent : Theme.border
            Behavior on border.color { ColorAnimation { duration: Theme.transitionMs } }

            property bool hovered: hover.containsMouse

            MouseArea {
                id: hover
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: Library.loadAlbum(itemId)
            }
            Column {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 6
                Cover {
                    width: parent.width
                    height: parent.width
                    coverArtId: model.coverArtId || ""
                }
                Text {
                    width: parent.width
                    text: title
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontPx
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: subtitle
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontPx - 2
                    elide: Text.ElideRight
                }
            }
        }
    }
}
