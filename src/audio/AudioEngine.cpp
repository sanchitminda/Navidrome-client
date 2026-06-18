// src/audio/AudioEngine.cpp
#include "AudioEngine.h"

#include "../subsonic/SubsonicClient.h"
#include "../subsonic/models/Models.h"
#include "../cache/TrackCache.h"
#include "../playback/PlayQueue.h"

#include <QAudioSink>
#include <QAudioBuffer>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QIODevice>
#include <QDebug>
#include <QMediaDevices>

namespace navplayer::audio {

namespace {

constexpr double kBands[] =
    { 31.0, 62.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0 };

}

AudioEngine::AudioEngine(subsonic::SubsonicClient* client,
                         cache::TrackCache* cache,
                         playback::PlayQueue* queue,
                         QObject* parent)
    : QObject(parent)
    , m_client(client)
    , m_cache(cache)
    , m_queue(queue) {
    m_eq.configure(48000, std::vector<double>(std::begin(kBands), std::end(kBands)));
    m_tap.configure(2, 1 << 14);  // 16384 frames ~= 340 ms @48k
    m_dsp = std::make_unique<DspChain>(&m_eq, &m_tap);
    m_dsp->setMasterVolume(m_volume);

    connect(&m_decoder, &DecoderThread::formatKnown,   this, &AudioEngine::onFormatKnown);
    connect(&m_decoder, &DecoderThread::bufferReady,   this, &AudioEngine::onBufferReady);
    connect(&m_decoder, &DecoderThread::finished,      this, &AudioEngine::onDecoderFinished);
    connect(&m_decoder, &DecoderThread::errorOccurred, this, &AudioEngine::onDecoderError);

    m_tick.setInterval(200);
    connect(&m_tick, &QTimer::timeout, this, &AudioEngine::tickPosition);
}

AudioEngine::~AudioEngine() { teardownPlayback(); }

void AudioEngine::setVolume(double v) {
    if (qFuzzyCompare(v, m_volume)) return;
    m_volume = v;
    if (m_dsp) m_dsp->setMasterVolume(v);
    emit volumeChanged();
}

void AudioEngine::applyEqGains(const QVariantList& g) {
    std::vector<double> gd(g.size());
    for (int i = 0; i < g.size(); ++i) gd[i] = g[i].toDouble();
    m_eq.setGainsDb(gd);
}

void AudioEngine::setEqEnabled(bool e) {
    if (m_dsp) m_dsp->setEqEnabled(e);
}

void AudioEngine::playTrack(const subsonic::Track& t) {
    teardownPlayback();
    m_curTrackId = t.id;
    m_curTitle   = t.title;
    m_curArtist  = t.artist;
    m_curAlbum   = t.album;
    m_curCover   = t.coverArtId;
    m_durationMs = qint64(t.duration) * 1000;
    m_positionMs = 0;
    m_dsp->setReplayGainDb(t.replayGainTrack);
    emit currentTrackChanged();
    emit durationChanged();

    // Cache lookup; if missing, stream + write sidecar.
    // ServerId resolution belongs to the upstream caller — we use queue's
    // active server id when available.
    int serverId = m_queue ? m_queue->activeServerId() : -1;
    QString cached = (m_cache && serverId >= 0)
                       ? m_cache->lookup(serverId, t.id) : QString();

    if (!cached.isEmpty()) {
        if (m_cache) m_cache->noteUsed(t.id);
        m_decoder.startFromFile(cached);
    } else if (m_client && m_queue) {
        const auto srv = m_queue->activeServer();
        QNetworkRequest req(m_client->streamUrl(srv, t.id, true));
        req.setRawHeader("User-Agent", "NavPlayer/0.1");
        m_streamReply = m_client->nam()->get(req);

        if (m_cache && serverId >= 0) {
            m_pendingCachePath = m_cache->allocPath(serverId, t.id,
                                                     t.suffix.isEmpty() ? "audio" : t.suffix);
            m_pendingServerId  = serverId;
            m_cacheWriter = new QFile(m_pendingCachePath + ".part", this);
            if (!m_cacheWriter->open(QIODevice::WriteOnly)) {
                delete m_cacheWriter;
                m_cacheWriter = nullptr;
            }
        }
        connect(m_streamReply, &QNetworkReply::readyRead, this, [this] {
            if (m_cacheWriter && m_streamReply)
                m_cacheWriter->write(m_streamReply->peek(m_streamReply->bytesAvailable()));
        });
        connect(m_streamReply, &QNetworkReply::finished, this, [this, t] {
            if (m_cacheWriter && m_streamReply) {
                if (m_streamReply->error() == QNetworkReply::NoError) {
                    m_cacheWriter->close();
                    QFile::rename(m_pendingCachePath + ".part", m_pendingCachePath);
                    m_cache->noteWritten(m_pendingServerId, t.id,
                                          m_pendingCachePath,
                                          QFileInfo(m_pendingCachePath).size());
                }
            }
        });
        m_decoder.startFromDevice(m_streamReply);
    }

    m_state = State::Playing;
    m_tick.start();
    emit stateChanged();

    if (m_client && m_queue)
        m_client->scrobble(m_queue->activeServer(), t.id, false);   // now-playing
}

void AudioEngine::playTrackFromVariant(const QVariantMap& m) {
    subsonic::Track t;
    t.id          = m.value("itemId").toString();
    if (t.id.isEmpty()) t.id = m.value("id").toString();
    t.title       = m.value("title").toString();
    t.albumId     = m.value("albumId").toString();
    t.album       = m.value("album").toString();
    t.artistId    = m.value("artistId").toString();
    t.artist      = m.value("artist").toString();
    if (t.artist.isEmpty()) t.artist = m.value("subtitle").toString();
    t.duration    = m.value("duration").toInt();
    t.coverArtId  = m.value("coverArtId").toString();
    t.suffix      = m.value("suffix").toString();
    t.replayGainTrack = m.value("replayGainTrack").toDouble();
    t.replayGainAlbum = m.value("replayGainAlbum").toDouble();
    playTrack(t);
}

void AudioEngine::onFormatKnown(const QAudioFormat& fmt) {
    m_currentFmt = fmt;
    if (m_sink) { m_sink->stop(); delete m_sink; m_sink = nullptr; m_sinkDev = nullptr; }

    m_eq.configure(fmt.sampleRate(),
                    std::vector<double>(std::begin(kBands), std::end(kBands)));
    m_tap.configure(fmt.channelCount(), 1 << 14);

    QAudioFormat sinkFmt = fmt;
    sinkFmt.setSampleFormat(QAudioFormat::Float);
    m_sink = new QAudioSink(QMediaDevices::defaultAudioOutput(), sinkFmt, this);
    m_sink->setVolume(1.0);   // we manage volume in DSP
    m_sinkDev = m_sink->start();
}

void AudioEngine::onBufferReady(const QAudioBuffer& buf) {
    if (!m_sinkDev) return;
    std::vector<float> out;
    int ch = 0, sr = 0;
    m_dsp->process(buf, &out, &ch, &sr);
    m_sinkDev->write(reinterpret_cast<const char*>(out.data()),
                      qint64(out.size() * sizeof(float)));
}

void AudioEngine::onDecoderFinished() {
    // Hand off to next track if queue has one.
    if (m_queue && m_queue->hasNext()) next();
    else stop();
}

void AudioEngine::onDecoderError(const QString& msg) {
    emit errorOccurred(msg);
    stop();
}

void AudioEngine::tickPosition() {
    if (m_state != State::Playing) return;
    m_positionMs += 200;
    emit positionChanged();
}

void AudioEngine::play() {
    if (m_state == State::Paused && m_sink) {
        m_sink->resume();
        m_state = State::Playing;
        m_tick.start();
        emit stateChanged();
    }
}
void AudioEngine::pause() {
    if (m_state == State::Playing && m_sink) {
        m_sink->suspend();
        m_state = State::Paused;
        m_tick.stop();
        emit stateChanged();
    }
}
void AudioEngine::togglePlayPause() {
    if (m_state == State::Playing)      pause();
    else if (m_state == State::Paused)  play();
    else if (m_queue) {
        auto t = m_queue->currentTrack();
        if (!t.id.isEmpty()) playTrack(t);
    }
}
void AudioEngine::stop() {
    teardownPlayback();
    m_state = State::Stopped;
    m_positionMs = 0;
    emit stateChanged();
    emit positionChanged();
}
void AudioEngine::seek(qint64 /*ms*/) {
    // QAudioDecoder seeking is awkward; v1 deliberately omits seek and we'll
    // re-decode-from-start as a follow-up. The UI scrubber shows position
    // and is bind-only for now.
}
void AudioEngine::next() {
    if (!m_queue || !m_queue->hasNext()) { stop(); return; }
    auto t = m_queue->advance();
    if (!t.id.isEmpty()) playTrack(t);
}
void AudioEngine::previous() {
    if (!m_queue) return;
    auto t = m_queue->retreat();
    if (!t.id.isEmpty()) playTrack(t);
}

void AudioEngine::teardownPlayback() {
    m_tick.stop();
    m_decoder.stop();
    if (m_streamReply) {
        m_streamReply->abort();
        m_streamReply->deleteLater();
        m_streamReply = nullptr;
    }
    if (m_cacheWriter) {
        m_cacheWriter->close();
        m_cacheWriter->deleteLater();
        m_cacheWriter = nullptr;
    }
    if (m_sink) {
        m_sink->stop();
        m_sink->deleteLater();
        m_sink = nullptr;
        m_sinkDev = nullptr;
    }
}

} // namespace navplayer::audio
