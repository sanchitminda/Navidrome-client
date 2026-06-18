// src/library/ServerManager.h
//
// Persistent set of configured Navidrome / Subsonic servers. Exposed to QML
// as a list model so the user can add/remove/switch servers from the UI.
// Passwords go through core::Secrets, never the SQLite db.

#pragma once

#include "../subsonic/ServerProfile.h"

#include <QAbstractListModel>
#include <QVariant>
#include <QVector>

namespace navplayer {
class Db;
class Settings;
}
namespace navplayer::subsonic { class SubsonicClient; }

namespace navplayer::library {

class ServerManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int activeIndex READ activeIndex NOTIFY activeChanged)
    Q_PROPERTY(QVariant activeProfile READ activeProfileVariant NOTIFY activeChanged)
public:
    enum Roles { IdRole = Qt::UserRole + 1, NameRole, UrlRole, UserRole, ActiveRole };

    ServerManager(Db* db, Settings* settings,
                   subsonic::SubsonicClient* client,
                   QObject* parent = nullptr);

    int rowCount(const QModelIndex& = {}) const override { return m_rows.size(); }
    QVariant data(const QModelIndex& idx, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int activeIndex() const;
    subsonic::ServerProfile activeProfile() const;
    QVariant activeProfileVariant() const;

    Q_INVOKABLE int  addServer(const QString& name, const QString& url,
                                const QString& user, const QString& password);
    Q_INVOKABLE bool removeServer(int id);
    Q_INVOKABLE void setActive(int id);

    /// Re-loads the row list and re-attaches credentials from the keystore.
    void refresh();

signals:
    void activeChanged();

private:
    Db*                            m_db;
    Settings*                      m_settings;
    subsonic::SubsonicClient*      m_client;
    QVector<subsonic::ServerProfile> m_rows;
};

} // namespace navplayer::library
