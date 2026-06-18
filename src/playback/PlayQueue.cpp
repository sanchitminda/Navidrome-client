// src/playback/PlayQueue.cpp
#include "PlayQueue.h"

#include <QRandomGenerator>
#include <algorithm>

namespace navplayer::playback {

PlayQueue::PlayQueue(QObject* parent) : QObject(parent) {}

void PlayQueue::setShuffle(bool v) {
    if (v == m_shuffle) return;
    m_shuffle = v;
    rebuildOrder();
    emit shuffleChanged();
    emit queueChanged();
}

void PlayQueue::setRepeat(int r) {
    if (r == int(m_repeat)) return;
    m_repeat = Repeat(r);
    emit repeatChanged();
}

void PlayQueue::setActiveServer(const subsonic::ServerProfile& srv) {
    m_active = srv;
}

void PlayQueue::replace(const QVector<subsonic::Track>& tracks, int startIndex) {
    m_tracks = tracks;
    const int maxIdx = static_cast<int>(qMax<qsizetype>(0, m_tracks.size() - 1));
    m_index  = std::clamp(startIndex, 0, maxIdx);
    rebuildOrder();
    emit queueChanged();
}

void PlayQueue::replaceFromVariant(const QVariantList& tracks, int startIndex) {
    QVector<subsonic::Track> v;
    v.reserve(tracks.size());
    for (const auto& tv : tracks) {
        const auto m = tv.toMap();
        subsonic::Track t;
        t.id          = m.value("id").toString();
        t.title       = m.value("title").toString();
        t.albumId     = m.value("albumId").toString();
        t.album       = m.value("album").toString();
        t.artistId    = m.value("artistId").toString();
        t.artist      = m.value("artist").toString();
        t.trackNo     = m.value("trackNo").toInt();
        t.duration    = m.value("duration").toInt();
        t.size        = m.value("size").toLongLong();
        t.contentType = m.value("contentType").toString();
        t.suffix      = m.value("suffix").toString();
        t.coverArtId  = m.value("coverArtId").toString();
        t.replayGainTrack = m.value("replayGainTrack").toDouble();
        t.replayGainAlbum = m.value("replayGainAlbum").toDouble();
        v.append(t);
    }
    replace(v, startIndex);
}

void PlayQueue::append(const subsonic::Track& t) {
    m_tracks.append(t);
    if (m_shuffle) m_order.append(m_tracks.size() - 1);
    if (m_index < 0) m_index = 0;
    emit queueChanged();
}

void PlayQueue::rebuildOrder() {
    m_order.resize(m_tracks.size());
    for (int i = 0; i < m_tracks.size(); ++i) m_order[i] = i;
    if (m_shuffle) {
        for (int i = m_order.size() - 1; i > 0; --i) {
            int j = QRandomGenerator::global()->bounded(i + 1);
            std::swap(m_order[i], m_order[j]);
        }
    }
}

subsonic::Track PlayQueue::currentTrack() const {
    if (m_index < 0 || m_index >= m_tracks.size()) return {};
    if (m_shuffle && !m_order.isEmpty())
        return m_tracks[m_order[m_index]];
    return m_tracks[m_index];
}

bool PlayQueue::hasNext() const {
    if (m_repeat == RepeatAll || m_repeat == RepeatOne) return !m_tracks.isEmpty();
    return m_index + 1 < m_tracks.size();
}

subsonic::Track PlayQueue::advance() {
    if (m_tracks.isEmpty()) return {};
    if (m_repeat == RepeatOne) return currentTrack();
    if (m_index + 1 >= m_tracks.size()) {
        if (m_repeat != RepeatAll) return {};
        m_index = 0;
    } else {
        ++m_index;
    }
    emit queueChanged();
    return currentTrack();
}

subsonic::Track PlayQueue::retreat() {
    if (m_tracks.isEmpty()) return {};
    if (m_index <= 0) m_index = 0;
    else --m_index;
    emit queueChanged();
    return currentTrack();
}

} // namespace navplayer::playback
