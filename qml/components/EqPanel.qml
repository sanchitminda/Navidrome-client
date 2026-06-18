// qml/components/EqPanel.qml — 10-band graphic EQ.
//
// Sliders snap to 1 dB. Curve preview is a faint stroke connecting the
// current gains. Profile dropdown loads/saves through EqProfileStore. The
// applied gains are pushed to AudioEngine via Audio.applyEqGains().

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import NavPlayer 1.0

Item {
    id: root
    property var gains: [0,0,0,0,0,0,0,0,0,0]
    property var labels: ["31","62","125","250","500","1k","2k","4k","8k","16k"]
    property int activeId: Settings.activeEqProfileId

    function applyGains(g) {
        gains = g.slice(0, 10)
        Audio.applyEqGains(gains)
        curve.requestPaint()
    }
    function loadProfile(id) {
        var g = EqProfiles.gainsFor(id)
        if (g.length === 10) { activeId = id; Settings.activeEqProfileId = id; applyGains(g) }
    }

    Component.onCompleted: {
        loadProfile(Settings.activeEqProfileId)
        Audio.setEqEnabled(Settings.eqEnabled)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        // Top row: profile picker, on/off, save controls
        RowLayout {
            spacing: 8
            Text { text: qsTr("Profile"); color: Theme.textMuted; font.pixelSize: Theme.fontPx }
            ComboBox {
                Layout.preferredWidth: 220
                model: EqProfiles
                textRole: "name"
                valueRole: "profileId"
                onActivated: root.loadProfile(currentValue)
            }
            CheckBox {
                text: qsTr("On")
                checked: Settings.eqEnabled
                onToggled: { Settings.eqEnabled = checked; Audio.setEqEnabled(checked) }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: qsTr("Save as…")
                onClicked: saveDialog.open()
            }
            Button {
                text: qsTr("Reset")
                onClicked: root.applyGains([0,0,0,0,0,0,0,0,0,0])
            }
        }

        // Curve preview
        Canvas {
            id: curve
            Layout.fillWidth: true
            Layout.preferredHeight: 70
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                ctx.fillStyle = Theme.bgElevated
                ctx.fillRect(0, 0, width, height)
                // 0 dB line
                ctx.strokeStyle = Theme.border
                ctx.beginPath(); ctx.moveTo(0, height/2); ctx.lineTo(width, height/2); ctx.stroke()
                // gains curve
                ctx.strokeStyle = Theme.accent
                ctx.lineWidth = 2
                ctx.beginPath()
                for (var i = 0; i < gains.length; ++i) {
                    var x = (i + 0.5) * width / gains.length
                    var y = height/2 - (gains[i] / 12.0) * (height/2 - 4)
                    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
                }
                ctx.stroke()
            }
            Connections {
                target: root
                function onGainsChanged() { curve.requestPaint() }
            }
        }

        // 10 vertical sliders
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            Repeater {
                model: 10
                delegate: ColumnLayout {
                    Layout.fillWidth: true
                    Slider {
                        Layout.alignment: Qt.AlignHCenter
                        orientation: Qt.Vertical
                        from: -12; to: 12
                        stepSize: 0.5
                        value: root.gains[index]
                        onMoved: {
                            var g = root.gains.slice()
                            g[index] = value
                            root.applyGains(g)
                        }
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: root.labels[index]
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontPx - 2
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: root.gains[index].toFixed(1) + " dB"
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontPx - 3
                    }
                }
            }
        }
    }

    // Save-as dialog
    Dialog {
        id: saveDialog
        modal: true
        title: qsTr("Save EQ profile")
        anchors.centerIn: parent
        background: Rectangle { color: Theme.bgPanel; radius: Theme.radius
                                 border.color: Theme.border }
        contentItem: ColumnLayout {
            spacing: 8
            TextField { id: nameField; placeholderText: qsTr("Profile name");
                        Layout.preferredWidth: 280 }
            RowLayout {
                spacing: 8
                Item { Layout.fillWidth: true }
                Button { text: qsTr("Cancel"); onClicked: saveDialog.close() }
                Button {
                    text: qsTr("Save")
                    onClicked: {
                        if (nameField.text.length === 0) return
                        var id = EqProfiles.saveProfile(nameField.text, root.gains, -1)
                        if (id > 0) { root.activeId = id; Settings.activeEqProfileId = id }
                        saveDialog.close()
                    }
                }
            }
        }
    }
}
