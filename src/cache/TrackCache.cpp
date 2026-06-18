// src/cache/TrackCache.cpp
#include "TrackCache.h"

#include "../core/Db.h"
#include "../core/Settings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>

namespace navplayer::cache {

TrackCache::TrackCache(Db* db, Settings* s, QObject* parent)
    : QObject(parent), m_db(db), m_settings(s) {
    m_root = QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
             + QStringLiteral("/tracks");
    QDir().mkpath(m_root);
}

QString TrackCache::lookup(int serverId, const QString& trackId) {
    QSqlQuery q(m_db->handle());
    q.prepare("SELECT path FROM track_cache WHERE server_id=? AND track_id=?");
    q.addBindValue(serverId);
    q.addBindValue(trackId);
    if (!q.exec() || !q.next()) return {};
    QString rel = q.value(0).toString();
    QString abs = m_root + '/' + rel;
    return QFile::exists(abs) ? abs : QString();
}

QString TrackCache::allocPath(int serverId, const QString& trackId,
                               const QString& suffix) {
    const QString sub = QString::number(serverId);
    QDir().mkpath(m_root + '/' + sub);
    QString safeSuffix = suffix.isEmpty() ? QStringLiteral("audio") : suffix;
    return m_root + '/' + sub + '/' + trackId + '.' + safeSuffix;
}

void TrackCache::noteWritten(int serverId, const QString& trackId,
                              const QString& path, qint64 bytes) {
    const QString rel = QDir(m_root).relativeFilePath(path);
    QSqlQuery q(m_db->handle());
    q.prepare("INSERT OR REPLACE INTO track_cache "
              "(track_id, server_id, path, bytes, hit_count, last_played) "
              "VALUES (?,?,?,?,COALESCE((SELECT hit_count FROM track_cache "
              "WHERE track_id=?),0), strftime('%s','now'))");
    q.addBindValue(trackId);
    q.addBindValue(serverId);
    q.addBindValue(rel);
    q.addBindValue(bytes);
    q.addBindValue(trackId);
    if (!q.exec()) qWarning("TrackCache write index failed: %s",
                            qUtf8Printable(q.lastError().text()));
    evictIfOverCap();
}

void TrackCache::noteUsed(const QString& trackId) {
    QSqlQuery q(m_db->handle());
    q.prepare("UPDATE track_cache SET last_played=strftime('%s','now'), "
              "hit_count = hit_count + 1 WHERE track_id=?");
    q.addBindValue(trackId);
    q.exec();
}

qint64 TrackCache::totalBytes() const {
    QSqlQuery q(m_db->handle());
    if (!q.exec("SELECT COALESCE(SUM(bytes),0) FROM track_cache") || !q.next())
        return 0;
    return q.value(0).toLongLong();
}

void TrackCache::evictIfOverCap() {
    const qint64 capBytes = qint64(m_settings->cacheCapMB()) * 1024LL * 1024LL;
    if (capBytes <= 0) return;

    while (totalBytes() > capBytes) {
        QSqlQuery q(m_db->handle());
        if (!q.exec("SELECT track_id, path, bytes FROM track_cache "
                    "ORDER BY last_played ASC LIMIT 1") || !q.next())
            break;
        const QString trackId = q.value(0).toString();
        const QString rel     = q.value(1).toString();
        QFile::remove(m_root + '/' + rel);
        QSqlQuery del(m_db->handle());
        del.prepare("DELETE FROM track_cache WHERE track_id=?");
        del.addBindValue(trackId);
        del.exec();
    }
}

} // namespace navplayer::cache
