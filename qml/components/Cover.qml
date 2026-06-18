// qml/components/Cover.qml — async cover-art loader with placeholder.
import QtQuick
import NavPlayer 1.0

Rectangle {
    id: root
    property string coverArtId: ""
    property int    sizePx: 256
    radius: Theme.radiusSmall
    color: Theme.bgPanel
    clip: true

    Image {
        id: img
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: true
        source: root.coverArtId.length
                  ? Subsonic.coverArtUrlForActive(root.coverArtId, root.sizePx)
                  : ""
    }

    // Placeholder note glyph when no art.
    Text {
        anchors.centerIn: parent
        visible: img.status !== Image.Ready
        text: "♪"
        color: Theme.textMuted
        font.pixelSize: Math.min(root.width, root.height) * 0.4
    }
}
