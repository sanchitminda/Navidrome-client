// qml/views/SettingsView.qml — servers, theme, visualizer, EQ profiles, cache.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import NavPlayer 1.0

ScrollView {
    contentWidth: availableWidth
    ColumnLayout {
        width: parent.parent ? parent.parent.width - 36 : 0
        anchors.margins: 18
        spacing: 24

        // ---- Servers ----------------------------------------------------
        GroupBox {
            title: qsTr("Servers")
            Layout.fillWidth: true
            ColumnLayout {
                anchors.fill: parent
                spacing: 10
                ListView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: contentHeight
                    interactive: false
                    model: Servers
                    spacing: 4
                    delegate: Rectangle {
                        width: ListView.view.width
                        height: 44
                        radius: Theme.radiusSmall
                        color: model.active ? Theme.accent : Theme.bgPanel
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10; anchors.rightMargin: 10
                            spacing: 8
                            Text { text: model.name; color: model.active ? "white" : Theme.text
                                    font.pixelSize: Theme.fontPx
                                    Layout.preferredWidth: 200 }
                            Text { text: model.url; color: Theme.textMuted
                                    font.pixelSize: Theme.fontPx - 2
                                    Layout.fillWidth: true; elide: Text.ElideRight }
                            Button { text: qsTr("Use"); enabled: !model.active
                                      onClicked: Servers.setActive(model.serverId) }
                            Button { text: qsTr("Remove")
                                      onClicked: Servers.removeServer(model.serverId) }
                        }
                    }
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }
                GridLayout {
                    columns: 2; rowSpacing: 6; columnSpacing: 8
                    Layout.fillWidth: true
                    Text { text: qsTr("Name"); color: Theme.textMuted }
                    TextField  { id: sName; Layout.fillWidth: true }
                    Text { text: qsTr("URL");  color: Theme.textMuted }
                    TextField  { id: sUrl;  Layout.fillWidth: true
                                 placeholderText: "https://music.example.com" }
                    Text { text: qsTr("User"); color: Theme.textMuted }
                    TextField  { id: sUser; Layout.fillWidth: true }
                    Text { text: qsTr("Password"); color: Theme.textMuted }
                    TextField  { id: sPass; Layout.fillWidth: true
                                 echoMode: TextInput.Password }
                    Item {}
                    Button {
                        text: qsTr("Add server")
                        onClicked: {
                            if (Servers.addServer(sName.text, sUrl.text,
                                                    sUser.text, sPass.text) > 0) {
                                sName.text = sUrl.text = sUser.text = sPass.text = ""
                            }
                        }
                    }
                }
            }
        }

        // ---- Theme + visualizer ----------------------------------------
        GroupBox {
            title: qsTr("Appearance")
            Layout.fillWidth: true
            GridLayout {
                anchors.fill: parent
                columns: 2; rowSpacing: 8; columnSpacing: 8
                Text { text: qsTr("Theme"); color: Theme.textMuted }
                ComboBox {
                    Layout.preferredWidth: 220
                    model: ["Modern", "Dark", "Retro", "Custom"]
                    currentIndex: model.indexOf(Settings.theme)
                    onActivated: Settings.theme = currentText
                }
                Text { text: qsTr("Visualizer"); color: Theme.textMuted }
                ComboBox {
                    Layout.preferredWidth: 220
                    model: ["Bars", "Waveform", "Radial", "Shader"]
                    currentIndex: model.indexOf(Settings.visualizer)
                    onActivated: Settings.visualizer = currentText
                }
                Text { text: qsTr("Custom theme JSON"); color: Theme.textMuted
                        Layout.alignment: Qt.AlignTop }
                TextArea {
                    id: customJson
                    Layout.fillWidth: true
                    Layout.preferredHeight: 140
                    text: JSON.stringify(Settings.customTheme || {}, null, 2)
                    onEditingFinished: {
                        try {
                            Settings.customTheme = JSON.parse(text)
                            if (Settings.theme !== "Custom") Settings.theme = "Custom"
                        } catch (e) { /* keep prior value */ }
                    }
                    font.family: Theme.fontMono
                    font.pixelSize: Theme.fontPx - 2
                }
            }
        }

        // ---- EQ profiles -----------------------------------------------
        GroupBox {
            title: qsTr("Equalizer profiles")
            Layout.fillWidth: true
            RowLayout {
                anchors.fill: parent
                spacing: 12
                EqProfileList {
                    Layout.preferredWidth: 280
                    Layout.preferredHeight: 260
                }
                EqPanel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 360
                }
            }
        }

        // ---- Cache -----------------------------------------------------
        GroupBox {
            title: qsTr("Smart cache")
            Layout.fillWidth: true
            RowLayout {
                anchors.fill: parent
                spacing: 12
                Text { text: qsTr("Cap (MB):"); color: Theme.textMuted }
                SpinBox {
                    from: 256; to: 65536; stepSize: 256
                    value: Settings.cacheCapMB
                    onValueModified: Settings.cacheCapMB = value
                }
            }
        }
    }
}
