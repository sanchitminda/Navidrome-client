// src/core/Db.cpp
#include "Db.h"

#include <QDir>
#include <QStandardPaths>
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>

namespace navplayer {

Db::Db(QObject* parent) : QObject(parent) {}
Db::~Db() { if (m_db.isOpen()) m_db.close(); }

bool Db::open() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    m_path = dir + QStringLiteral("/navplayer.db");

    m_db = QSqlDatabase::addDatabase("QSQLITE", "navplayer");
    m_db.setDatabaseName(m_path);
    if (!m_db.open()) {
        qWarning() << "Could not open db:" << m_db.lastError().text();
        return false;
    }
    QSqlQuery q(m_db);
    q.exec("PRAGMA journal_mode = WAL");
    q.exec("PRAGMA synchronous  = NORMAL");
    q.exec("PRAGMA foreign_keys = ON");
    return migrate();
}

bool Db::migrate() {
    QSqlQuery q(m_db);
    const char* schema[] = {
        "CREATE TABLE IF NOT EXISTS schema_version (v INTEGER PRIMARY KEY)",

        "CREATE TABLE IF NOT EXISTS servers ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " name TEXT NOT NULL,"
        " url  TEXT NOT NULL,"
        " username TEXT NOT NULL,"
        " api_version TEXT,"
        " created_at INTEGER NOT NULL DEFAULT (strftime('%s','now')))",

        // EQ profiles. gains/qs/freqs are JSON arrays of length = band count.
        "CREATE TABLE IF NOT EXISTS eq_profiles ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " name TEXT NOT NULL UNIQUE,"
        " kind TEXT NOT NULL DEFAULT 'graphic',"   // graphic | parametric
        " gains_json TEXT NOT NULL,"
        " qs_json    TEXT,"
        " freqs_json TEXT,"
        " is_builtin INTEGER NOT NULL DEFAULT 0,"
        " created_at INTEGER NOT NULL DEFAULT (strftime('%s','now')))",

        // Smart cache index. path is relative to cache root.
        "CREATE TABLE IF NOT EXISTS track_cache ("
        " track_id TEXT PRIMARY KEY,"
        " server_id INTEGER NOT NULL REFERENCES servers(id) ON DELETE CASCADE,"
        " path TEXT NOT NULL,"
        " bytes INTEGER NOT NULL,"
        " hit_count INTEGER NOT NULL DEFAULT 0,"
        " last_played INTEGER NOT NULL DEFAULT (strftime('%s','now')))",
        "CREATE INDEX IF NOT EXISTS idx_track_cache_lru ON track_cache(last_played)",

        "CREATE TABLE IF NOT EXISTS recently_played ("
        " server_id INTEGER NOT NULL,"
        " track_id  TEXT    NOT NULL,"
        " played_at INTEGER NOT NULL DEFAULT (strftime('%s','now')),"
        " PRIMARY KEY (server_id, track_id, played_at))",
    };
    for (const char* s : schema) {
        if (!q.exec(s)) {
            qWarning() << "Migration failed:" << q.lastError().text() << "stmt:" << s;
            return false;
        }
    }
    return true;
}

} // namespace navplayer
