// src/library/PlaylistModel.h
#pragma once

#include "../subsonic/models/Models.h"
#include "../subsonic/ServerProfile.h"

#include <QAbstractListModel>
#include <QVector>

namespace navplayer::subsonic { class SubsonicClient; }

namespace navplayer::library {

class PlaylistModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit PlaylistModel(subsonic::SubsonicClient* client, QObject* parent = nullptr);
    int rowCount(const QModelIndex& = {}) const override { return m_playlists.size(); }
    QVariant data(const QModelIndex& idx, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void setServer(const subsonic::ServerProfile& p);
    Q_INVOKABLE void loadPlaylists();
    Q_INVOKABLE void loadPlaylist(const QString& id);

    QVector<subsonic::Track> tracksFor(const QString& id) const {
        return m_playlistTracks.value(id);
    }

signals:
    void playlistLoaded(const QString& id);

private:
    subsonic::SubsonicClient* m_client;
    subsonic::ServerProfile   m_server;
    QVector<subsonic::Playlist> m_playlists;
    QHash<QString, QVector<subsonic::Track>> m_playlistTracks;
};

} // namespace navplayer::library
