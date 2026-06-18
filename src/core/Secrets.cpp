// src/core/Secrets.cpp
//
// Portable obfuscated fallback. NOT a real keystore — see Secrets.h for the
// production swap-in plan (DPAPI on Windows, libsecret on Linux). This keeps
// the project building everywhere on day one without optional deps.

#include "Secrets.h"

#include <QSettings>
#include <QByteArray>
#include <QCryptographicHash>
#include <QHostInfo>
#include <QSysInfo>

namespace navplayer {

namespace {

QByteArray xorKey() {
    // A per-machine "secret" that's better than a hardcoded constant.
    // Still defeatable; treat as obfuscation only.
    QByteArray seed = QSysInfo::machineUniqueId();
    if (seed.isEmpty()) seed = QHostInfo::localHostName().toUtf8();
    return QCryptographicHash::hash(seed + "navplayer-v1",
                                     QCryptographicHash::Sha256);
}

QByteArray xorBytes(const QByteArray& in, const QByteArray& key) {
    QByteArray out(in.size(), 0);
    for (int i = 0; i < in.size(); ++i)
        out[i] = in[i] ^ key[i % key.size()];
    return out;
}

QString settingsKey(const QString& service, const QString& account) {
    return QStringLiteral("secrets/") + service + '/' + account;
}

} // anonymous

bool Secrets::store(const QString& service, const QString& account,
                    const QString& secret) {
    QSettings s;
    auto enc = xorBytes(secret.toUtf8(), xorKey()).toBase64();
    s.setValue(settingsKey(service, account), QString::fromLatin1(enc));
    return true;
}

QString Secrets::load(const QString& service, const QString& account) {
    QSettings s;
    auto enc = s.value(settingsKey(service, account)).toString();
    if (enc.isEmpty()) return {};
    auto dec = xorBytes(QByteArray::fromBase64(enc.toLatin1()), xorKey());
    return QString::fromUtf8(dec);
}

void Secrets::remove(const QString& service, const QString& account) {
    QSettings s;
    s.remove(settingsKey(service, account));
}

} // namespace navplayer
