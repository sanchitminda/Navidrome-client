// qml/Main.qml — root application window.
//
// Layout:
//   ┌─────────────────────────────────────────────────────────────┐
//   │ ServerSwitcher                                              │
//   ├──────────┬──────────────────────────────────────────────────┤
//   │ Sidebar  │ StackView for views                              │
//   │ Home     │                                                  │
//   │ Albums   │                                                  │
//   │ Artists  │                                                  │
//   │ Plists   │                                                  │
//   │ Search   │                                                  │
//   │ Settings │                                                  │
//   ├──────────┴──────────────────────────────────────────────────┤
//   │ NowPlayingBar (cover, title, scrubber, controls, EQ open)   │
//   └─────────────────────────────────────────────────────────────┘

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window
import NavPlayer 1.0

ApplicationWindow {
    id: root
    width: 1240
    height: 780
    visible: true
    title: qsTr("NavPlayer")
    color: Theme.bg

    function showMainWindow() { root.show(); root.raise(); root.requestActivate() }
    function toggleMiniPlayer() {
        if (mini.visible) mini.hide()
        else { mini.show(); mini.raise() }
    }

    // Hide instead of quit; tray keeps the app alive.
    onClosing: function(close) { close.accepted = false; root.hide() }

    // The ServerManager → models wiring happens in C++ (App::loadQml). Here
    // we just kick off the initial load when a server is active.
    Connections {
        target: Servers
        function onActiveChanged() {
            if (Servers.activeIndex >= 0) Library.loadAlbums("newest", 100)
        }
    }
    Component.onCompleted: {
        if (Servers.activeIndex >= 0) Library.loadAlbums("newest", 100)
    }

    // Global media-key shortcuts (window-focused only; OS-level hotkeys are
    // a follow-up).
    Shortcut { sequences: ["Media Play",     "Space"]; onActivated: Audio.togglePlayPause() }
    Shortcut { sequence:  "Media Next";              onActivated: Audio.next() }
    Shortcut { sequence:  "Media Previous";          onActivated: Audio.previous() }
    Shortcut { sequence:  "Media Stop";              onActivated: Audio.stop() }
    Shortcut { sequence:  "Ctrl+F"; onActivated: nav.currentIndex = 4 }    // search

    // Top bar with server switcher and a small "now playing" status.
    header: Rectangle {
        height: 48
        color: Theme.bgElevated
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            spacing: 12
            ServerSwitcher { Layout.preferredWidth: 280 }
            Item { Layout.fillWidth: true }
            Text {
                color: Theme.textMuted
                font.pixelSize: Theme.fontPx
                text: Audio.currentTrackTitle.length
                       ? "♪ " + Audio.currentTrackTitle + " — " + Audio.currentTrackArtist
                       : "—"
            }
        }
    }

    // Bottom now-playing bar with embedded visualizer.
    footer: NowPlayingBar { id: footerBar; height: 96 }

    // Main split: sidebar | view stack
    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {                                     // Sidebar
            Layout.preferredWidth: 220
            Layout.fillHeight: true
            color: Theme.bgPanel
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 4

                Repeater {
                    id: nav
                    property int currentIndex: 0
                    model: [
                        {label: qsTr("Home"),     view: "HomeView"},
                        {label: qsTr("Albums"),   view: "AlbumsView"},
                        {label: qsTr("Artists"),  view: "ArtistsView"},
                        {label: qsTr("Playlists"),view: "PlaylistsView"},
                        {label: qsTr("Search"),   view: "SearchView"},
                        {label: qsTr("Settings"), view: "SettingsView"},
                    ]
                    delegate: Rectangle {
                        Layout.fillWidth: true
                        height: 38
                        radius: Theme.radiusSmall
                        color: nav.currentIndex === index ? Theme.accent : "transparent"
                        Behavior on color { ColorAnimation { duration: Theme.transitionMs } }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 14
                            text: modelData.label
                            color: nav.currentIndex === index ? "white" : Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontPx
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                nav.currentIndex = index
                                stack.replace("views/" + modelData.view + ".qml")
                            }
                        }
                    }
                }
            }
        }

        StackView {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            initialItem: "views/HomeView.qml"
        }
    }

    // The togglable, frameless, always-on-top mini-player window.
    MiniPlayer { id: mini }
}
