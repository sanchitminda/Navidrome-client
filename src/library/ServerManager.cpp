// src/library/ServerManager.cpp
#include "ServerManager.h"

#include "../core/Db.h"
#include "../core/Settings.h"
#include "../core/Secrets.h"
#include "../subsonic/SubsonicClient.h"

#include <QSqlQuery>
#include <QSqlError>

namespace navplayer::library {

ServerManager::ServerManager(Db* db, Settings* s,
                              subsonic::SubsonicClient* client, QObject* parent)
    : QAbstractListModel(parent), m_db(db), m_settings(s), m_client(client) {
    refresh();
}

QHash<int, QByteArray> ServerManager::roleNames() const {
    return {{IdRole,"serverId"},{NameRole,"name"},{UrlRole,"url"},
            {UserRole,"username"},{ActiveRole,"active"}};
}

QVariant ServerManager::data(const QModelIndex& idx, int role) const {
    if (!idx.isValid() || idx.row() >= m_rows.size()) return {};
    const auto& r = m_rows[idx.row()];
    switch (role) {
        case IdRole:     return r.id;
        case NameRole:   return r.name;
        case UrlRole:    return r.url;
        case UserRole:   return r.user;
        case ActiveRole: return r.id == m_settings->activeServerId();
    }
    return {};
}

int ServerManager::activeIndex() const {
    int aid = m_settings->activeServerId();
    for (int i = 0; i < m_rows.size(); ++i) if (m_rows[i].id == aid) return i;
    return -1;
}

subsonic::ServerProfile ServerManager::activeProfile() const {
    int i = activeIndex();
    return i < 0 ? subsonic::ServerProfile{} : m_rows[i];
}

QVariant ServerManager::activeProfileVariant() const {
    auto p = activeProfile();
    QVariantMap m;
    m["id"]         = p.id;
    m["name"]       = p.name;
    m["url"]        = p.url;
    m["user"]       = p.user;
    m["isValid"]    = p.isValid();
    m["apiVersion"] = p.apiVersion;
    return m;
}

void ServerManager::refresh() {
    beginResetModel();
    m_rows.clear();
    QSqlQuery q(m_db->handle());
    if (q.exec("SELECT id, name, url, username, COALESCE(api_version,'1.16.1') "
               "FROM servers ORDER BY id ASC")) {
        while (q.next()) {
            subsonic::ServerProfile p;
            p.id         = q.value(0).toInt();
            p.name       = q.value(1).toString();
            p.url        = q.value(2).toString();
            p.user       = q.value(3).toString();
            p.apiVersion = q.value(4).toString();
            p.password   = Secrets::load(QStringLiteral("navplayer:") + QString::number(p.id),
                                          p.user);
            m_rows.append(p);
        }
    }
    endResetModel();
    emit activeChanged();
}

int ServerManager::addServer(const QString& name, const QString& url,
                              const QString& user, const QString& password) {
    QSqlQuery q(m_db->handle());
    q.prepare("INSERT INTO servers (name, url, username) VALUES (?,?,?)");
    q.addBindValue(name);
    q.addBindValue(url);
    q.addBindValue(user);
    if (!q.exec()) {
        qWarning("addServer: %s", qUtf8Printable(q.lastError().text()));
        return -1;
    }
    int id = q.lastInsertId().toInt();
    Secrets::store(QStringLiteral("navplayer:") + QString::number(id), user, password);
    refresh();
    if (m_settings->activeServerId() < 0) setActive(id);
    return id;
}

bool ServerManager::removeServer(int id) {
    QSqlQuery q(m_db->handle());
    q.prepare("DELETE FROM servers WHERE id=?");
    q.addBindValue(id);
    if (!q.exec()) return false;
    Secrets::remove(QStringLiteral("navplayer:") + QString::number(id), {});
    if (m_settings->activeServerId() == id) m_settings->setActiveServerId(-1);
    refresh();
    return true;
}

void ServerManager::setActive(int id) {
    m_settings->setActiveServerId(id);
    emit activeChanged();
    // Notify rows to re-emit ActiveRole.
    if (rowCount() > 0)
        emit dataChanged(index(0), index(rowCount()-1), {ActiveRole});
}

} // namespace navplayer::library
