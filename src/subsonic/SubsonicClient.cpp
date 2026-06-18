// src/subsonic/SubsonicClient.cpp
//
// Subsonic API v1.16.1+ client. Builds salted-token URLs (u, t=md5(p+s), s,
// v, c, f=json), fires QNetworkRequest, and parses the small JSON envelope
// (`subsonic-response`). Errors surface as `requestError`.

#include "SubsonicClient.h"
#include "../cache/ArtCache.h"

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QUrlQuery>
#include <QDateTime>

namespace navplayer::subsonic {

namespace {

QString randomSalt(int len = 8) {
    static const char alpha[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    QString s;
    s.reserve(len);
    for (int i = 0; i < len; ++i)
        s.append(alpha[QRandomGenerator::global()->bounded(int(sizeof(alpha) - 1))]);
    return s;
}

QString md5Hex(const QString& s) {
    return QCryptographicHash::hash(s.toUtf8(), QCryptographicHash::Md5).toHex();
}

Track readTrack(const QJsonObject& o) {
    Track t;
    t.id          = o.value("id").toString();
    t.title       = o.value("title").toString();
    t.albumId     = o.value("albumId").toString();
    t.album       = o.value("album").toString();
    t.artistId    = o.value("artistId").toString();
    t.artist      = o.value("artist").toString();
    t.trackNo     = o.value("track").toInt();
    t.discNo      = o.value("discNumber").toInt();
    t.year        = o.value("year").toInt();
    t.duration    = o.value("duration").toInt();
    t.size        = static_cast<qint64>(o.value("size").toDouble());
    t.contentType = o.value("contentType").toString();
    t.suffix      = o.value("suffix").toString();
    t.bitRate     = o.value("bitRate").toInt();
    t.coverArtId  = o.value("coverArt").toString();
    t.genre       = o.value("genre").toString();
    if (o.contains("replayGain")) {
        auto rg = o.value("replayGain").toObject();
        t.replayGainTrack = rg.value("trackGain").toDouble();
        t.replayGainAlbum = rg.value("albumGain").toDouble();
    }
    return t;
}

Album readAlbum(const QJsonObject& o) {
    Album a;
    a.id         = o.value("id").toString();
    a.name       = o.value("name").toString();
    a.artistId   = o.value("artistId").toString();
    a.artist     = o.value("artist").toString();
    a.year       = o.value("year").toInt();
    a.songCount  = o.value("songCount").toInt();
    a.duration   = o.value("duration").toInt();
    a.coverArtId = o.value("coverArt").toString();
    a.genre      = o.value("genre").toString();
    a.created    = QDateTime::fromString(o.value("created").toString(), Qt::ISODate);
    return a;
}

Artist readArtist(const QJsonObject& o) {
    Artist a;
    a.id         = o.value("id").toString();
    a.name       = o.value("name").toString();
    a.albumCount = o.value("albumCount").toInt();
    a.coverArtId = o.value("coverArt").toString();
    return a;
}

Playlist readPlaylist(const QJsonObject& o) {
    Playlist p;
    p.id         = o.value("id").toString();
    p.name       = o.value("name").toString();
    p.owner      = o.value("owner").toString();
    p.songCount  = o.value("songCount").toInt();
    p.duration   = o.value("duration").toInt();
    p.coverArtId = o.value("coverArt").toString();
    p.created    = QDateTime::fromString(o.value("created").toString(), Qt::ISODate);
    p.changed    = QDateTime::fromString(o.value("changed").toString(), Qt::ISODate);
    return p;
}

} // anonymous

SubsonicClient::SubsonicClient(cache::ArtCache* artCache, QObject* parent)
    : QObject(parent), m_nam(new QNetworkAccessManager(this)), m_art(artCache) {}

SubsonicClient::~SubsonicClient() = default;

QUrl SubsonicClient::buildUrl(const ServerProfile& srv,
                               const QString& endpoint,
                               const QList<QPair<QString,QString>>& params) const {
    QString base = srv.url;
    while (base.endsWith('/')) base.chop(1);
    QUrl url(base + QStringLiteral("/rest/") + endpoint);

    const QString salt = randomSalt();
    const QString token = md5Hex(srv.password + salt);

    QUrlQuery q;
    q.addQueryItem("u", srv.user);
    q.addQueryItem("t", token);
    q.addQueryItem("s", salt);
    q.addQueryItem("v", srv.apiVersion);
    q.addQueryItem("c", srv.client);
    q.addQueryItem("f", "json");
    for (const auto& kv : params) q.addQueryItem(kv.first, kv.second);
    url.setQuery(q);
    return url;
}

QUrl SubsonicClient::streamUrl(const ServerProfile& srv,
                               const QString& trackId, bool preferRaw) const {
    QList<QPair<QString,QString>> p { {"id", trackId} };
    if (preferRaw) p.append(QPair<QString,QString>{"format", "raw"});
    return buildUrl(srv, "stream", p);
}

QUrl SubsonicClient::coverArtUrl(const ServerProfile& srv,
                                  const QString& coverArtId, int sizePx) const {
    if (coverArtId.isEmpty()) return {};
    QList<QPair<QString,QString>> p { {"id", coverArtId} };
    if (sizePx > 0) p.append(QPair<QString,QString>{"size", QString::number(sizePx)});
    return buildUrl(srv, "getCoverArt", p);
}

QUrl SubsonicClient::coverArtUrlForActive(const QString& coverArtId, int sizePx) const {
    if (!m_activeProvider) return {};
    auto srv = m_activeProvider();
    if (!srv.isValid()) return {};
    return coverArtUrl(srv, coverArtId, sizePx);
}

QNetworkReply* SubsonicClient::doGet(const ServerProfile& srv,
                                      const QString& endpoint,
                                      const QList<QPair<QString,QString>>& params) {
    QNetworkRequest req(buildUrl(srv, endpoint, params));
    req.setRawHeader("User-Agent", "NavPlayer/0.1 (Qt)");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                      QNetworkRequest::NoLessSafeRedirectPolicy);
    return m_nam->get(req);
}

bool SubsonicClient::extractSubsonicResponse(const QByteArray& body,
                                             QJsonObject* outResp,
                                             QString* outError,
                                             QString* outServerVersion) {
    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(body, &err);
    if (err.error != QJsonParseError::NoError) {
        if (outError) *outError = "Invalid JSON: " + err.errorString();
        return false;
    }
    auto root = doc.object().value("subsonic-response").toObject();
    if (root.isEmpty()) {
        if (outError) *outError = "Missing subsonic-response envelope";
        return false;
    }
    if (outServerVersion) *outServerVersion = root.value("version").toString();
    if (root.value("status").toString() != "ok") {
        auto e = root.value("error").toObject();
        if (outError)
            *outError = QStringLiteral("Subsonic %1: %2")
                .arg(e.value("code").toInt())
                .arg(e.value("message").toString());
        return false;
    }
    if (outResp) *outResp = root;
    return true;
}

// ---- API methods ---------------------------------------------------------

void SubsonicClient::ping(const ServerProfile& srv) {
    auto* r = doGet(srv, "ping");
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QString version, error;
        QJsonObject resp;
        if (r->error() != QNetworkReply::NoError) {
            emit pingFinished(false, {}, r->errorString());
            return;
        }
        bool ok = extractSubsonicResponse(r->readAll(), &resp, &error, &version);
        emit pingFinished(ok, version, error);
    });
}

void SubsonicClient::getAlbumList(const ServerProfile& srv,
                                  const QString& type, int size, int offset) {
    auto* r = doGet(srv, "getAlbumList2", {
        {"type",   type},
        {"size",   QString::number(size)},
        {"offset", QString::number(offset)},
    });
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QString error; QJsonObject resp;
        if (!extractSubsonicResponse(r->readAll(), &resp, &error)) {
            emit requestError("getAlbumList2", error); return;
        }
        QVector<Album> out;
        for (auto v : resp.value("albumList2").toObject().value("album").toArray())
            out.append(readAlbum(v.toObject()));
        emit albumListReceived(out);
    });
}

void SubsonicClient::getAlbum(const ServerProfile& srv, const QString& albumId) {
    auto* r = doGet(srv, "getAlbum", {{"id", albumId}});
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QString error; QJsonObject resp;
        if (!extractSubsonicResponse(r->readAll(), &resp, &error)) {
            emit requestError("getAlbum", error); return;
        }
        auto o = resp.value("album").toObject();
        Album a = readAlbum(o);
        QVector<Track> tracks;
        for (auto v : o.value("song").toArray()) tracks.append(readTrack(v.toObject()));
        emit albumReceived(a, tracks);
    });
}

void SubsonicClient::getArtists(const ServerProfile& srv) {
    auto* r = doGet(srv, "getArtists");
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QString error; QJsonObject resp;
        if (!extractSubsonicResponse(r->readAll(), &resp, &error)) {
            emit requestError("getArtists", error); return;
        }
        QVector<Artist> out;
        for (auto idxV : resp.value("artists").toObject().value("index").toArray()) {
            for (auto av : idxV.toObject().value("artist").toArray())
                out.append(readArtist(av.toObject()));
        }
        emit artistsReceived(out);
    });
}

void SubsonicClient::getArtist(const ServerProfile& srv, const QString& artistId) {
    auto* r = doGet(srv, "getArtist", {{"id", artistId}});
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QString error; QJsonObject resp;
        if (!extractSubsonicResponse(r->readAll(), &resp, &error)) {
            emit requestError("getArtist", error); return;
        }
        auto ao = resp.value("artist").toObject();
        Artist a = readArtist(ao);
        QVector<Album> albums;
        for (auto v : ao.value("album").toArray()) albums.append(readAlbum(v.toObject()));
        emit artistReceived(a, albums);
    });
}

void SubsonicClient::getPlaylists(const ServerProfile& srv) {
    auto* r = doGet(srv, "getPlaylists");
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QString error; QJsonObject resp;
        if (!extractSubsonicResponse(r->readAll(), &resp, &error)) {
            emit requestError("getPlaylists", error); return;
        }
        QVector<Playlist> out;
        for (auto v : resp.value("playlists").toObject().value("playlist").toArray())
            out.append(readPlaylist(v.toObject()));
        emit playlistsReceived(out);
    });
}

void SubsonicClient::getPlaylist(const ServerProfile& srv, const QString& id) {
    auto* r = doGet(srv, "getPlaylist", {{"id", id}});
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QString error; QJsonObject resp;
        if (!extractSubsonicResponse(r->readAll(), &resp, &error)) {
            emit requestError("getPlaylist", error); return;
        }
        auto po = resp.value("playlist").toObject();
        Playlist p = readPlaylist(po);
        QVector<Track> tracks;
        for (auto v : po.value("entry").toArray()) tracks.append(readTrack(v.toObject()));
        emit playlistReceived(p, tracks);
    });
}

void SubsonicClient::search(const ServerProfile& srv, const QString& query) {
    auto* r = doGet(srv, "search3", {{"query", query},
                                       {"songCount",   "100"},
                                       {"albumCount",  "50"},
                                       {"artistCount", "30"}});
    connect(r, &QNetworkReply::finished, this, [this, r]() {
        r->deleteLater();
        QString error; QJsonObject resp;
        if (!extractSubsonicResponse(r->readAll(), &resp, &error)) {
            emit requestError("search3", error); return;
        }
        auto sr = resp.value("searchResult3").toObject();
        QVector<Artist> arts;
        QVector<Album>  albs;
        QVector<Track>  trks;
        for (auto v : sr.value("artist").toArray()) arts.append(readArtist(v.toObject()));
        for (auto v : sr.value("album").toArray())  albs.append(readAlbum (v.toObject()));
        for (auto v : sr.value("song").toArray())   trks.append(readTrack (v.toObject()));
        emit searchReceived(arts, albs, trks);
    });
}

void SubsonicClient::scrobble(const ServerProfile& srv,
                               const QString& trackId, bool submission) {
    auto* r = doGet(srv, "scrobble", {{"id", trackId},
                                        {"submission", submission ? "true" : "false"}});
    connect(r, &QNetworkReply::finished, this, [r]() { r->deleteLater(); });
}

void SubsonicClient::star(const ServerProfile& srv,
                           const QString& trackId, bool starred) {
    auto* r = doGet(srv, starred ? "star" : "unstar", {{"id", trackId}});
    connect(r, &QNetworkReply::finished, this, [r]() { r->deleteLater(); });
}

} // namespace navplayer::subsonic
