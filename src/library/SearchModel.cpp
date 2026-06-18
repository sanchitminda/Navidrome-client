// src/library/SearchModel.cpp
#include "SearchModel.h"

#include "../subsonic/SubsonicClient.h"

namespace navplayer::library {

SearchModel::SearchModel(subsonic::SubsonicClient* client, QObject* parent)
    : QAbstractListModel(parent), m_client(client) {
    connect(m_client, &subsonic::SubsonicClient::searchReceived, this,
            [this](const QVector<subsonic::Artist>& arts,
                   const QVector<subsonic::Album>&  albs,
                   const QVector<subsonic::Track>&  trks) {
        beginResetModel();
        m_rows.clear();
        for (const auto& a : arts) m_rows.append({"artist", a.id, a.name,
                                                  QString::number(a.albumCount)+" albums",
                                                  a.coverArtId});
        for (const auto& a : albs) m_rows.append({"album",  a.id, a.name, a.artist, a.coverArtId});
        for (const auto& t : trks) m_rows.append({"track",  t.id, t.title,
                                                  t.artist + " — " + t.album,
                                                  t.coverArtId});
        endResetModel();
    });
}

QHash<int, QByteArray> SearchModel::roleNames() const {
    return {
        {Qt::UserRole+1, "kind"},
        {Qt::UserRole+2, "itemId"},
        {Qt::UserRole+3, "title"},
        {Qt::UserRole+4, "subtitle"},
        {Qt::UserRole+5, "coverArtId"},
    };
}

QVariant SearchModel::data(const QModelIndex& idx, int role) const {
    if (!idx.isValid() || idx.row() >= m_rows.size()) return {};
    const auto& r = m_rows[idx.row()];
    switch (role) {
        case Qt::UserRole+1: return r.kind;
        case Qt::UserRole+2: return r.itemId;
        case Qt::UserRole+3: return r.title;
        case Qt::UserRole+4: return r.subtitle;
        case Qt::UserRole+5: return r.coverArtId;
    }
    return {};
}

void SearchModel::setServer(const subsonic::ServerProfile& p) { m_server = p; }
void SearchModel::search(const QString& q) {
    if (m_server.isValid() && !q.isEmpty()) m_client->search(m_server, q);
}

} // namespace navplayer::library
