// qml/components/ServerSwitcher.qml — combo to pick the active server.
import QtQuick
import QtQuick.Controls.Basic
import NavPlayer 1.0

Rectangle {
    radius: Theme.radiusSmall
    color: Theme.bgPanel
    border.color: Theme.border

    ComboBox {
        anchors.fill: parent
        model: Servers
        textRole: "name"
        valueRole: "serverId"
        currentIndex: Servers.activeIndex >= 0 ? Servers.activeIndex : 0
        onActivated: Servers.setActive(currentValue)
        displayText: Servers.activeIndex >= 0
            ? "🎵 " + currentText
            : qsTr("Add a server in Settings")
    }
}
