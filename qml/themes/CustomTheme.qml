// qml/themes/CustomTheme.qml — surface the user-edited tokens.
// The actual values come from Settings.customTheme JSON which Theme.qml
// reads at apply time. This file exists for the qmldir / build manifest;
// runtime rendering uses Theme.qml's _applyCustom().
import QtQuick
QtObject { property string name: "Custom" }
