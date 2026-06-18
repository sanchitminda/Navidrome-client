// src/core/Secrets.h
//
// Cross-platform credential storage. v1 ships a portable XOR-obfuscated
// fallback so the code compiles cleanly without libsecret/Keychain. The
// production path will swap in:
//   - Windows: DPAPI via CryptProtectData/CryptUnprotectData
//   - Linux:   libsecret (org.freedesktop.Secret.Service)
// The interface is intentionally small so swap-in is a single-file change.

#pragma once

#include <QString>
#include <QByteArray>

namespace navplayer {

class Secrets {
public:
    /// Persists `secret` for the given (service, account). Overwrites.
    static bool store(const QString& service, const QString& account,
                      const QString& secret);

    /// Retrieves a previously-stored secret, or empty string if not found.
    static QString load(const QString& service, const QString& account);

    /// Removes the stored secret. No-op if missing.
    static void remove(const QString& service, const QString& account);
};

} // namespace navplayer
