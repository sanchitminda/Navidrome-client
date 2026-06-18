// src/playback/Mpris.h
//
// Linux-only MPRIS2 D-Bus surface. Lets KDE/GNOME media widgets, BT headsets,
// and `playerctl` talk to NavPlayer. Two interfaces:
//   org.mpris.MediaPlayer2
//   org.mpris.MediaPlayer2.Player
//
// v1 ships a minimal implementation: PlayPause/Next/Previous/Stop, plus a
// PropertyChanged signal for PlaybackStatus and Metadata. The bus name is
// org.mpris.MediaPlayer2.navplayer.

#pragma once

#ifdef NAVPLAYER_HAS_MPRIS

#include <QObject>
#include <QVariant>
#include <QVariantMap>

namespace navplayer::audio    { class AudioEngine; }
namespace navplayer::playback { class PlayQueue;   }

namespace navplayer::playback {

class Mpris : public QObject {
    Q_OBJECT
public:
    Mpris(audio::AudioEngine* engine, PlayQueue* queue, QObject* parent = nullptr);

private slots:
    void publishMetadata();
    void publishStatus();

private:
    audio::AudioEngine* m_engine;
    PlayQueue*          m_queue;
};

} // namespace navplayer::playback

#endif
