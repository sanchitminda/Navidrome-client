// src/core/HotkeyManager.h
#pragma once

#include <QObject>

class QQmlApplicationEngine;

namespace navplayer {

namespace audio { class AudioEngine; }

/// Listens for Qt::Key_MediaPlay/Pause/Next/Previous keys delivered to the
/// app's window. Real OS-global hotkeys are out of scope for v1; on Linux the
/// MPRIS2 surface gives us the same effect via the desktop environment, and
/// on Windows we keep the door open for a RegisterHotKey shim later.
class HotkeyManager : public QObject {
    Q_OBJECT
public:
    HotkeyManager(audio::AudioEngine* engine, QObject* parent = nullptr);
    void install(QQmlApplicationEngine* engine);

private:
    audio::AudioEngine* m_audio;
};

} // namespace navplayer
