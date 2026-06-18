// src/subsonic/ServerProfile.h
#pragma once

#include <QString>

namespace navplayer::subsonic {

/// A single configured Navidrome / Subsonic-compatible server.
/// `password` is held in memory while the app runs; persistence goes through
/// core::Secrets — never SQLite — so the DB never sees plaintext.
struct ServerProfile {
    int     id = -1;
    QString name;
    QString url;          // e.g. https://music.example.com (no trailing slash)
    QString user;
    QString password;     // in-memory only
    QString apiVersion = QStringLiteral("1.16.1");
    QString client     = QStringLiteral("NavPlayer");

    bool isValid() const { return !url.isEmpty() && !user.isEmpty(); }
};

} // namespace navplayer::subsonic
