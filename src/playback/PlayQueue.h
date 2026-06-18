// src/playback/PlayQueue.h
//
// Holds the current play queue (a list of subsonic::Track), the index,
// repeat/shuffle state, and resolves the active server (used by AudioEngine
// to build stream URLs and by the cache to scope per-server).

#pragma once

#include "../subsonic/models/Models.h"
#include "../subsonic/ServerProfile.h"

#include <QObject>
#include <QVariant>
#include <QVector>

namespace navplayer::playback {

class PlayQueue : public QObject {
    Q_OBJECT
    Q_PROPERTY(int  count  READ count  NOTIFY queueChanged)
    Q_PROPERTY(int  currentIndex READ currentIndex NOTIFY queueChanged)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY shuffleChanged)
    Q_PROPERTY(int  repeat  READ repeat  WRITE setRepeat  NOTIFY repeatChanged)
public:
    enum Repeat { Off, RepeatAll, RepeatOne };
    Q_ENUM(Repeat)

    explicit PlayQueue(QObject* parent = nullptr);

    int  count()        const { return m_tracks.size(); }
    int  currentIndex() const { return m_index; }
    bool shuffle()      const { return m_shuffle; }
    int  repeat()       const { return int(m_repeat); }
    void setShuffle(bool v);
    void setRepeat(int r);

    void setActiveServer(const subsonic::ServerProfile& srv);
    const subsonic::ServerProfile& activeServer() const { return m_active; }
    int activeServerId() const { return m_active.id; }

    void replace(const QVector<subsonic::Track>& tracks, int startIndex = 0);
    Q_INVOKABLE void replaceFromVariant(const QVariantList& tracks, int startIndex = 0);
    void append(const subsonic::Track& t);

    subsonic::Track currentTrack() const;
    subsonic::Track advance();
    subsonic::Track retreat();
    bool hasNext() const;

signals:
    void queueChanged();
    void shuffleChanged();
    void repeatChanged();

private:
    QVector<subsonic::Track>      m_tracks;
    QVector<int>                  m_order;   // shuffled view
    int                           m_index = -1;
    bool                          m_shuffle = false;
    Repeat                        m_repeat  = Off;
    subsonic::ServerProfile       m_active;

    void rebuildOrder();
};

} // namespace navplayer::playback
