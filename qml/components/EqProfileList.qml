// qml/components/EqProfileList.qml — sidebar list of profiles for SettingsView.
import QtQuick
import QtQuick.Layouts
import NavPlayer 1.0

ListView {
    id: list
    model: EqProfiles
    spacing: 4
    delegate: Rectangle {
        width: list.width
        height: 36
        radius: Theme.radiusSmall
        color: Settings.activeEqProfileId === model.profileId ? Theme.accent : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.transitionMs } }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            Text {
                text: model.name + (model.isBuiltin ? "" : " ✎")
                color: Settings.activeEqProfileId === model.profileId ? "white" : Theme.text
                font.pixelSize: Theme.fontPx
                Layout.fillWidth: true
            }
            Text {
                text: model.isBuiltin ? "" : "Custom"
                color: Theme.textMuted
                font.pixelSize: Theme.fontPx - 2
            }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: Settings.activeEqProfileId = model.profileId
        }
    }
}
