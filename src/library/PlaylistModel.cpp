// src/library/PlaylistModel.cpp
#include "PlaylistModel.h"

#include "../subsonic/SubsonicClient.h"

namespace navplayer::library {

PlaylistModel::PlaylistModel(subsonic::SubsonicClient* client, QObject* parent)
    : QAbstractListModel(parent), m_client(client) {
    connect(m_client, &subsonic::SubsonicClient::playlistsReceived, this,
            [this](const QVector<subsonic::Playlist>& p) {
        beginResetModel();
        m_playlists = p;
        endResetModel();
    });
    connect(m_client, &subsonic::SubsonicClient::playlistReceived, this,
            [this](const subsonic::Playlist& p, const QVector<subsonic::Track>& t) {
        m_playlistTracks[p.id] = t;
        emit playlistLoaded(p.id);
    });
}

QHash<int, QByteArray> PlaylistModel::roleNames() const {
    return {
        {Qt::UserRole+1, "itemId"},
        {Qt::UserRole+2, "name"},
        {Qt::UserRole+3, "owner"},
        {Qt::UserRole+4, "songCount"},
        {Qt::UserRole+5, "duration"},
        {Qt::UserRole+6, "coverArtId"},
    };
}

QVariant PlaylistModel::data(const QModelIndex& idx, int role) const {
    if (!idx.isValid() || idx.row() >= m_playlists.size()) return {};
    const auto& p = m_playlists[idx.row()];
    switch (role) {
        case Qt::UserRole+1: return p.id;
        case Qt::UserRole+2: return p.name;
        case Qt::UserRole+3: return p.owner;
        case Qt::UserRole+4: return p.songCount;
        case Qt::UserRole+5: return p.duration;
        case Qt::UserRole+6: return p.coverArtId;
    }
    return {};
}

void PlaylistModel::setServer(const subsonic::ServerProfile& p) { m_server = p; }
void PlaylistModel::loadPlaylists() { if (m_server.isValid()) m_client->getPlaylists(m_server); }
void PlaylistModel::loadPlaylist(const QString& id) {
    if (m_server.isValid()) m_client->getPlaylist(m_server, id);
}

} // namespace navplayer::library
