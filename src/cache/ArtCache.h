// src/cache/ArtCache.h
#pragma once

#include <QObject>

class QNetworkDiskCache;

namespace navplayer::cache {

/// Wraps QNetworkDiskCache scoped to ~/.cache/navplayer/art.
/// Currently a thin holder; the disk cache is attached by the SubsonicClient's
/// QNetworkAccessManager when it requests cover-art URLs.
class ArtCache : public QObject {
    Q_OBJECT
public:
    explicit ArtCache(QObject* parent = nullptr);
    ~ArtCache() override;

    QNetworkDiskCache* diskCache() { return m_dc; }

private:
    QNetworkDiskCache* m_dc = nullptr;
};

} // namespace navplayer::cache
