// src/cache/ArtCache.cpp
#include "ArtCache.h"

#include <QDir>
#include <QNetworkDiskCache>
#include <QStandardPaths>

namespace navplayer::cache {

ArtCache::ArtCache(QObject* parent) : QObject(parent) {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
        + QStringLiteral("/art");
    QDir().mkpath(dir);
    m_dc = new QNetworkDiskCache(this);
    m_dc->setCacheDirectory(dir);
    m_dc->setMaximumCacheSize(256LL * 1024 * 1024);  // 256 MB cap for art
}

ArtCache::~ArtCache() = default;

} // namespace navplayer::cache
