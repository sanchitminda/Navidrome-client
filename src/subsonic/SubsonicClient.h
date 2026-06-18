// src/subsonic/SubsonicClient.h
#pragma once

#include "ServerProfile.h"
#include "models/Models.h"

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVector>
#include <QUrl>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;
class QJsonObject;

namespace navplayer::cache { class ArtCache; }

namespace navplayer::subsonic {

/// Subsonic v1.16+ API client. Returns results via signals so QML and C++
/// callers can both consume them. The client is stateless w.r.t. the active
/// server — every request takes a `ServerProfile` so it works for the multi-
/// server case (e.g. background prefetch from a non-active server).
class SubsonicClient : public QObject {
    Q_OBJECT
public:
    explicit SubsonicClient(cache::ArtCache* artCache = nullptr,
                             QObject* parent = nullptr);
    ~SubsonicClient() override;

    QNetworkAccessManager* nam() const { return m_nam; }

    /// Build a fully-signed URL for the given Subsonic endpoint and params.
    QUrl buildUrl(const ServerProfile& srv,
                  const QString& endpoint,
                  const QList<QPair<QString,QString>>& params = {}) const;

    /// Build the streaming URL for a track. Used by AudioEngine.
    Q_INVOKABLE QUrl streamUrl(const ServerProfile& srv, const QString& trackId,
                    bool preferRaw = true) const;

    /// Cover-art URL with optional size constraint.
    Q_INVOKABLE QUrl coverArtUrl(const ServerProfile& srv, const QString& coverArtId,
                      int sizePx = 0) const;

    /// QML-friendly: builds a cover-art URL using the active server (looked
    /// up via the ServerManager wired from App). The QVariantMap form lives
    /// only for QML callers; C++ code should use the typed overload.
    Q_INVOKABLE QUrl coverArtUrlForActive(const QString& coverArtId, int sizePx = 0) const;
    void setActiveProfileProvider(std::function<ServerProfile()> fn) { m_activeProvider = std::move(fn); }

public slots:
    void ping(const ServerProfile& srv);
    void getAlbumList(const ServerProfile& srv,
                      const QString& type = QStringLiteral("newest"),
                      int size = 100, int offset = 0);
    void getAlbum(const ServerProfile& srv, const QString& albumId);
    void getArtists(const ServerProfile& srv);
    void getArtist(const ServerProfile& srv, const QString& artistId);
    void getPlaylists(const ServerProfile& srv);
    void getPlaylist(const ServerProfile& srv, const QString& id);
    void search(const ServerProfile& srv, const QString& query);
    void scrobble(const ServerProfile& srv, const QString& trackId, bool submission);
    void star(const ServerProfile& srv, const QString& trackId, bool starred);

signals:
    void pingFinished(bool ok, const QString& serverVersion, const QString& error);
    void albumListReceived(const QVector<Album>& albums);
    void albumReceived(const Album& album, const QVector<Track>& tracks);
    void artistsReceived(const QVector<Artist>& artists);
    void artistReceived(const Artist& a, const QVector<Album>& albums);
    void playlistsReceived(const QVector<Playlist>& playlists);
    void playlistReceived(const Playlist& p, const QVector<Track>& tracks);
    void searchReceived(const QVector<Artist>& artists,
                        const QVector<Album>& albums,
                        const QVector<Track>& tracks);
    void requestError(const QString& endpoint, const QString& message);

private:
    QNetworkReply* doGet(const ServerProfile& srv,
                         const QString& endpoint,
                         const QList<QPair<QString,QString>>& params = {});

    static bool extractSubsonicResponse(const QByteArray& body,
                                        QJsonObject* outResp,
                                        QString* outError,
                                        QString* outServerVersion = nullptr);

    QNetworkAccessManager* m_nam = nullptr;
    cache::ArtCache*       m_art = nullptr;
    std::function<ServerProfile()> m_activeProvider;
};

} // namespace navplayer::subsonic
