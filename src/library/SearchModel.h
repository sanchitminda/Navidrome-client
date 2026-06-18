// src/library/SearchModel.h
//
// Single search-results model with three role kinds: artists, albums, tracks.
// QML reads `kind` and `index` to dispatch click handlers.

#pragma once

#include "../subsonic/models/Models.h"
#include "../subsonic/ServerProfile.h"

#include <QAbstractListModel>
#include <QVector>

namespace navplayer::subsonic { class SubsonicClient; }

namespace navplayer::library {

class SearchModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit SearchModel(subsonic::SubsonicClient* client, QObject* parent = nullptr);

    int rowCount(const QModelIndex& = {}) const override { return m_rows.size(); }
    QVariant data(const QModelIndex& idx, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void setServer(const subsonic::ServerProfile& p);
    Q_INVOKABLE void search(const QString& query);

private:
    struct Row {
        QString kind;       // "artist" | "album" | "track"
        QString itemId;
        QString title;
        QString subtitle;
        QString coverArtId;
    };

    subsonic::SubsonicClient* m_client;
    subsonic::ServerProfile   m_server;
    QVector<Row>              m_rows;
};

} // namespace navplayer::library
