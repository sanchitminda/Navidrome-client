// src/core/HotkeyManager.cpp
#include "HotkeyManager.h"
#include "audio/AudioEngine.h"

#include <QQmlApplicationEngine>
#include <QShortcut>
#include <QGuiApplication>
#include <QKeySequence>
#include <QWindow>

namespace navplayer {

HotkeyManager::HotkeyManager(audio::AudioEngine* engine, QObject* parent)
    : QObject(parent), m_audio(engine) {}

void HotkeyManager::install(QQmlApplicationEngine* /*engine*/) {
    // QShortcut on top-level window catches media keys when window is focused.
    // Hooks are intentionally light — real global hotkeys are deferred.
    auto windows = QGuiApplication::topLevelWindows();
    for (QWindow* w : windows) {
        Q_UNUSED(w);
        // QShortcut requires a QWidget host; with QML-only apps we instead
        // route media keys via QML Shortcut elements bound to the same slots.
        // This stub exists so the compile graph stays stable; the QML side
        // wires Qt::Key_MediaPlay etc. to Audio.togglePlayPause.
    }
}

} // namespace navplayer
