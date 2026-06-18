// qml/themes/Theme.qml
// QML singleton — the design-token surface. Every other QML file references
// Theme.* instead of hard-coded colors so swapping themes is one assignment.
//
// Tokens are loaded from the active theme file (Modern/Dark/Retro) or the
// user-edited custom theme. Changing Settings.theme triggers a reload via
// the binding on `tokens`.
pragma Singleton

import QtQuick
import NavPlayer 1.0

QtObject {
    id: theme

    // ---- The set of tokens every UI element binds to ------------------
    property color  bg          : "#0e0f12"
    property color  bgElevated  : "#161821"
    property color  bgPanel     : "#1c1f2b"
    property color  border      : "#262a36"
    property color  text        : "#e8eaf2"
    property color  textMuted   : "#8a8fa3"
    property color  accent      : "#7c5cff"
    property color  accent2     : "#33d6c4"
    property color  positive    : "#3ddc84"
    property color  negative    : "#ff4f6b"
    property real   radius      : 10
    property real   radiusSmall : 6
    property int    transitionMs: 220
    property string fontFamily  : "Inter"
    property string fontMono    : "JetBrains Mono"
    property real   fontPx      : 14
    property real   fontPxLg    : 18
    property real   fontPxXl    : 26

    // Visualizer color cues
    property color  vizPrimary  : accent
    property color  vizSecondary: accent2

    // ---- Loader: pick a theme file based on Settings.theme ------------
    function _load(name) {
        switch (name) {
            case "Modern": _apply(modern);  break;
            case "Retro":  _apply(retro);   break;
            case "Custom": _applyCustom();  break;
            case "Dark":
            default:       _apply(dark);    break;
        }
    }
    function _apply(t) {
        bg = t.bg; bgElevated = t.bgElevated; bgPanel = t.bgPanel;
        border = t.border; text = t.text; textMuted = t.textMuted;
        accent = t.accent; accent2 = t.accent2;
        positive = t.positive; negative = t.negative;
        radius = t.radius; radiusSmall = t.radiusSmall;
        transitionMs = t.transitionMs;
        fontFamily = t.fontFamily; fontMono = t.fontMono;
        fontPx = t.fontPx; fontPxLg = t.fontPxLg; fontPxXl = t.fontPxXl;
        vizPrimary = t.vizPrimary; vizSecondary = t.vizSecondary;
    }
    function _applyCustom() {
        var t = Settings.customTheme;
        if (!t || Object.keys(t).length === 0) { _apply(dark); return; }
        if (t.bg)         bg          = t.bg;
        if (t.bgElevated) bgElevated  = t.bgElevated;
        if (t.bgPanel)    bgPanel     = t.bgPanel;
        if (t.border)     border      = t.border;
        if (t.text)       text        = t.text;
        if (t.textMuted)  textMuted   = t.textMuted;
        if (t.accent)     accent      = t.accent;
        if (t.accent2)    accent2     = t.accent2;
        if (t.fontFamily) fontFamily  = t.fontFamily;
    }

    // Three built-in token sets, written as plain JS objects for cheap swap.
    readonly property var dark: ({
        bg:"#0e0f12", bgElevated:"#161821", bgPanel:"#1c1f2b",
        border:"#262a36", text:"#e8eaf2", textMuted:"#8a8fa3",
        accent:"#7c5cff", accent2:"#33d6c4",
        positive:"#3ddc84", negative:"#ff4f6b",
        radius:10, radiusSmall:6, transitionMs:220,
        fontFamily:"Inter", fontMono:"JetBrains Mono",
        fontPx:14, fontPxLg:18, fontPxXl:26,
        vizPrimary:"#7c5cff", vizSecondary:"#33d6c4"
    })
    readonly property var modern: ({
        bg:"#f6f7fb", bgElevated:"#ffffff", bgPanel:"#eef0f7",
        border:"#dfe2ee", text:"#0c1024", textMuted:"#5b637a",
        accent:"#5b7cff", accent2:"#16c2a3",
        positive:"#0bb37a", negative:"#e5395d",
        radius:14, radiusSmall:8, transitionMs:260,
        fontFamily:"Inter", fontMono:"JetBrains Mono",
        fontPx:14, fontPxLg:18, fontPxXl:28,
        vizPrimary:"#5b7cff", vizSecondary:"#16c2a3"
    })
    readonly property var retro: ({
        bg:"#0a0014", bgElevated:"#13002a", bgPanel:"#1a0337",
        border:"#5b1f9b", text:"#ffd0ff", textMuted:"#ff7ad9",
        accent:"#ff2bd6", accent2:"#3df0ff",
        positive:"#00ffa6", negative:"#ff5273",
        radius:4, radiusSmall:2, transitionMs:120,
        fontFamily:"VT323", fontMono:"VT323",
        fontPx:16, fontPxLg:22, fontPxXl:34,
        vizPrimary:"#ff2bd6", vizSecondary:"#3df0ff"
    })

    Component.onCompleted: _load(Settings.theme)

    // Live theme switching
    property var _settingsConn: Connections {
        target: Settings
        function onThemeChanged()        { theme._load(Settings.theme) }
        function onCustomThemeChanged()  {
            if (Settings.theme === "Custom") theme._load("Custom")
        }
    }
}
