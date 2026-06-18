// src/library/LibraryModel.h
//
// Surfaces Album / Artist / Track lists from the SubsonicClient as a single
// list-style model. The active type is selected via setKind() so QML views
// can re-use one model. The active server is captured from setServer().

#pragma once

#include "../subsonic/models/Models.h"
#include "../subsonic/ServerProfile.h"

#include <QAbstractListModel>
#include <QVector>

namespace navplayer::subsonic { class SubsonicClient; }

namespace navplayer::library {

class LibraryModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString kind READ kind WRITE setKind NOTIFY kindChanged)
public:
    enum Kind { Albums, Artists, Tracks };

    explicit LibraryModel(subsonic::SubsonicClient* client, QObject* parent = nullptr);

    int rowCount(const QModelIndex& = {}) const override;
    QVariant data(const QModelIndex& idx, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString kind() const;
    void    setKind(const QString& k);

    Q_INVOKABLE void setServer(const subsonic::ServerProfile& p);
    Q_INVOKABLE void loadAlbums(const QString& type = "newest", int size = 100);
    Q_INVOKABLE void loadArtists();
    Q_INVOKABLE void loadAlbum(const QString& albumId);
    Q_INVOKABLE void loadArtist(const QString& artistId);

    QVector<subsonic::Track> tracksFor(const QString& albumId) const {
        return m_albumTracks.value(albumId);
    }

signals:
    void kindChanged();
    void albumLoaded(const QString& albumId);

private:
    subsonic::SubsonicClient* m_client;
    subsonic::ServerProfile   m_server;
    Kind                      m_kind = Albums;

    QVector<subsonic::Album>  m_albums;
    QVector<subsonic::Artist> m_artists;
    QVector<subsonic::Track>  m_tracks;

    QHash<QString, QVector<subsonic::Track>> m_albumTracks;
};

} // namespace navplayer::library
