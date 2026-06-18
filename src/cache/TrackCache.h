// src/cache/TrackCache.h
#pragma once

#include <QObject>
#include <QString>
#include <QHash>

namespace navplayer {
class Db;
class Settings;
}

namespace navplayer::cache {

/// Smart LRU disk cache for streamed audio.
///
///   * Lookup by (server_id, track_id) → returns an absolute file path if
///     cached, or empty string.
///   * `noteWritten()` registers a freshly-downloaded file and runs
///     LRU eviction down to `Settings::cacheCapMB`.
///   * Files live under QStandardPaths::CacheLocation/tracks; the SQLite
///     index keeps last-played timestamps for cheap LRU.
class TrackCache : public QObject {
    Q_OBJECT
public:
    TrackCache(Db* db, Settings* settings, QObject* parent = nullptr);

    QString rootDir() const { return m_root; }

    /// Returns an absolute path if cached, else empty.
    QString lookup(int serverId, const QString& trackId);

    /// Reserve a path for a track that's about to be written.
    /// Caller must atomically rename into this on completion.
    QString allocPath(int serverId, const QString& trackId,
                      const QString& suffix);

    /// Register a successfully-written cached file.
    void noteWritten(int serverId, const QString& trackId,
                     const QString& path, qint64 bytes);

    /// Bump LRU on play.
    void noteUsed(const QString& trackId);

private:
    void evictIfOverCap();
    qint64 totalBytes() const;

    Db*       m_db;
    Settings* m_settings;
    QString   m_root;
};

} // namespace navplayer::cache
