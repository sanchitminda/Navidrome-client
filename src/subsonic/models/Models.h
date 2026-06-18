// src/subsonic/models/Models.h
#pragma once

#include <QString>
#include <QMetaType>
#include <QDateTime>
#include <QVector>

namespace navplayer::subsonic {

struct Track {
    QString id;
    QString title;
    QString albumId;
    QString album;
    QString artistId;
    QString artist;
    int     trackNo  = 0;
    int     discNo   = 0;
    int     year     = 0;
    int     duration = 0;     // seconds
    qint64  size     = 0;
    QString contentType;
    QString suffix;
    int     bitRate  = 0;
    QString coverArtId;
    QString genre;
    double  replayGainTrack = 0.0;  // dB
    double  replayGainAlbum = 0.0;  // dB
};

struct Album {
    QString id;
    QString name;
    QString artistId;
    QString artist;
    int     year    = 0;
    int     songCount = 0;
    int     duration  = 0;
    QString coverArtId;
    QString genre;
    QDateTime created;
};

struct Artist {
    QString id;
    QString name;
    int     albumCount = 0;
    QString coverArtId;
};

struct Playlist {
    QString id;
    QString name;
    QString owner;
    int     songCount = 0;
    int     duration  = 0;
    QString coverArtId;
    QDateTime created;
    QDateTime changed;
};

} // namespace navplayer::subsonic

Q_DECLARE_METATYPE(navplayer::subsonic::Track)
Q_DECLARE_METATYPE(navplayer::subsonic::Album)
Q_DECLARE_METATYPE(navplayer::subsonic::Artist)
Q_DECLARE_METATYPE(navplayer::subsonic::Playlist)
