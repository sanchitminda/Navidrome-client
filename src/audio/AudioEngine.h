// src/audio/AudioEngine.h
//
// Owns the decoder + DSP + audio sink. Exposes Q_PROPERTY surface for QML so
// the player bar binds directly. Also drives the PlayQueue (next/prev) and
// scrobbles back to the active server.

#pragma once

#include "BiquadEq.h"
#include "DspChain.h"
#include "PcmTap.h"
#include "DecoderThread.h"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariant>
#include <QAudioFormat>
#include <memory>
#include <vector>

class QAudioSink;
class QIODevice;
class QNetworkReply;
class QFile;

namespace navplayer::subsonic { class SubsonicClient; struct Track; }
namespace navplayer::cache { class TrackCache; }
namespace navplayer::playback { class PlayQueue; }

namespace navplayer::audio {

class AudioEngine : public QObject {
    Q_OBJECT
    Q_PROPERTY(State    state         READ state         NOTIFY stateChanged)
    Q_PROPERTY(qint64   position      READ position      NOTIFY positionChanged)
    Q_PROPERTY(qint64   duration      READ duration      NOTIFY durationChanged)
    Q_PROPERTY(double   volume        READ volume        WRITE setVolume        NOTIFY volumeChanged)
    Q_PROPERTY(QString  currentTrackTitle  READ currentTrackTitle  NOTIFY currentTrackChanged)
    Q_PROPERTY(QString  currentTrackArtist READ currentTrackArtist NOTIFY currentTrackChanged)
    Q_PROPERTY(QString  currentTrackAlbum  READ currentTrackAlbum  NOTIFY currentTrackChanged)
    Q_PROPERTY(QString  currentCoverArtId  READ currentCoverArtId  NOTIFY currentTrackChanged)

public:
    enum class State { Stopped, Playing, Paused };
    Q_ENUM(State)

    AudioEngine(subsonic::SubsonicClient* client,
                cache::TrackCache* cache,
                playback::PlayQueue* queue,
                QObject* parent = nullptr);
    ~AudioEngine() override;

    PcmTap*   tap() { return &m_tap; }
    BiquadEq* eq()  { return &m_eq;  }
    DspChain* dsp() { return m_dsp.get(); }

    State    state()    const { return m_state; }
    qint64   position() const { return m_positionMs; }
    qint64   duration() const { return m_durationMs; }
    double   volume()   const { return m_volume; }
    void     setVolume(double v);

    QString currentTrackTitle()  const { return m_curTitle; }
    QString currentTrackArtist() const { return m_curArtist; }
    QString currentTrackAlbum()  const { return m_curAlbum; }
    QString currentCoverArtId()  const { return m_curCover; }

public slots:
    void playTrack(const subsonic::Track& t);
    Q_INVOKABLE void playTrackFromVariant(const QVariantMap& t);
    void play();
    void pause();
    void togglePlayPause();
    void stop();
    void seek(qint64 positionMs);
    void next();
    void previous();

    void applyEqGains(const QVariantList& gainsDb);
    void setEqEnabled(bool enabled);

signals:
    void stateChanged();
    void positionChanged();
    void durationChanged();
    void volumeChanged();
    void currentTrackChanged();
    void errorOccurred(const QString& message);

private slots:
    void onFormatKnown(const QAudioFormat& fmt);
    void onBufferReady(const QAudioBuffer& buf);
    void onDecoderFinished();
    void onDecoderError(const QString& msg);
    void tickPosition();

private:
    void teardownPlayback();

    subsonic::SubsonicClient* m_client;
    cache::TrackCache*        m_cache;
    playback::PlayQueue*      m_queue;

    DecoderThread             m_decoder;
    BiquadEq                  m_eq;
    PcmTap                    m_tap;
    std::unique_ptr<DspChain> m_dsp;

    QAudioSink*               m_sink = nullptr;
    QIODevice*                m_sinkDev = nullptr;     // sink->start()
    QNetworkReply*            m_streamReply = nullptr;
    QFile*                    m_cacheWriter = nullptr;
    QString                   m_pendingCachePath;
    int                       m_pendingServerId = -1;

    State    m_state = State::Stopped;
    qint64   m_positionMs = 0;
    qint64   m_durationMs = 0;
    double   m_volume     = 0.7;

    QString  m_curTrackId, m_curTitle, m_curArtist, m_curAlbum, m_curCover;
    QTimer   m_tick;
    QAudioFormat m_currentFmt;
};

} // namespace navplayer::audio
