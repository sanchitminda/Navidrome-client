// src/library/LibraryModel.cpp
#include "LibraryModel.h"

#include "../subsonic/SubsonicClient.h"

namespace navplayer::library {

LibraryModel::LibraryModel(subsonic::SubsonicClient* client, QObject* parent)
    : QAbstractListModel(parent), m_client(client) {
    connect(m_client, &subsonic::SubsonicClient::albumListReceived, this,
            [this](const QVector<subsonic::Album>& a) {
        if (m_kind != Albums) return;
        beginResetModel();
        m_albums = a;
        endResetModel();
    });
    connect(m_client, &subsonic::SubsonicClient::artistsReceived, this,
            [this](const QVector<subsonic::Artist>& a) {
        if (m_kind != Artists) return;
        beginResetModel();
        m_artists = a;
        endResetModel();
    });
    connect(m_client, &subsonic::SubsonicClient::albumReceived, this,
            [this](const subsonic::Album& a, const QVector<subsonic::Track>& tracks) {
        m_albumTracks[a.id] = tracks;
        emit albumLoaded(a.id);
    });
}

int LibraryModel::rowCount(const QModelIndex&) const {
    switch (m_kind) {
        case Albums:  return m_albums.size();
        case Artists: return m_artists.size();
        case Tracks:  return m_tracks.size();
    }
    return 0;
}

QHash<int, QByteArray> LibraryModel::roleNames() const {
    return {
        {Qt::UserRole+1, "itemId"},
        {Qt::UserRole+2, "title"},
        {Qt::UserRole+3, "subtitle"},
        {Qt::UserRole+4, "coverArtId"},
        {Qt::UserRole+5, "duration"},
        {Qt::UserRole+6, "artistId"},
        {Qt::UserRole+7, "albumId"},
    };
}

QVariant LibraryModel::data(const QModelIndex& idx, int role) const {
    if (!idx.isValid()) return {};
    const int r = idx.row();
    if (m_kind == Albums && r < m_albums.size()) {
        const auto& a = m_albums[r];
        switch (role) {
            case Qt::UserRole+1: return a.id;
            case Qt::UserRole+2: return a.name;
            case Qt::UserRole+3: return a.artist;
            case Qt::UserRole+4: return a.coverArtId;
            case Qt::UserRole+5: return a.duration;
            case Qt::UserRole+6: return a.artistId;
            case Qt::UserRole+7: return a.id;
        }
    } else if (m_kind == Artists && r < m_artists.size()) {
        const auto& a = m_artists[r];
        switch (role) {
            case Qt::UserRole+1: return a.id;
            case Qt::UserRole+2: return a.name;
            case Qt::UserRole+3: return QString::number(a.albumCount) + " albums";
            case Qt::UserRole+4: return a.coverArtId;
        }
    } else if (m_kind == Tracks && r < m_tracks.size()) {
        const auto& t = m_tracks[r];
        switch (role) {
            case Qt::UserRole+1: return t.id;
            case Qt::UserRole+2: return t.title;
            case Qt::UserRole+3: return t.artist;
            case Qt::UserRole+4: return t.coverArtId;
            case Qt::UserRole+5: return t.duration;
            case Qt::UserRole+6: return t.artistId;
            case Qt::UserRole+7: return t.albumId;
        }
    }
    return {};
}

QString LibraryModel::kind() const {
    switch (m_kind) {
        case Albums:  return "albums";
        case Artists: return "artists";
        case Tracks:  return "tracks";
    }
    return "albums";
}

void LibraryModel::setKind(const QString& k) {
    Kind nk = (k == "artists") ? Artists : (k == "tracks") ? Tracks : Albums;
    if (nk == m_kind) return;
    beginResetModel();
    m_kind = nk;
    endResetModel();
    emit kindChanged();
}

void LibraryModel::setServer(const subsonic::ServerProfile& p) { m_server = p; }

void LibraryModel::loadAlbums(const QString& type, int size) {
    if (!m_server.isValid()) return;
    setKind("albums");
    m_client->getAlbumList(m_server, type, size);
}

void LibraryModel::loadArtists() {
    if (!m_server.isValid()) return;
    setKind("artists");
    m_client->getArtists(m_server);
}

void LibraryModel::loadAlbum(const QString& albumId) {
    if (!m_server.isValid()) return;
    m_client->getAlbum(m_server, albumId);
}

void LibraryModel::loadArtist(const QString& artistId) {
    if (!m_server.isValid()) return;
    m_client->getArtist(m_server, artistId);
}

} // namespace navplayer::library
