// src/main.cpp
//
// Entry point. Two responsibilities:
//   1. CLI smoke-test path (`--ping`) for verification step #2 in the plan,
//      so we can confirm the Subsonic client works before any UI is on screen.
//   2. Normal GUI launch with a single-instance lock (so a second navplayer
//      invocation just raises the existing window).

#include "App.h"
#include "subsonic/SubsonicClient.h"
#include "subsonic/ServerProfile.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTextStream>
#include <QTimer>
#include <iostream>

namespace {

constexpr const char* kSocketKey = "navplayer.singleton.v1";

// Try to ping the existing instance. Returns true if another instance is
// already running.
bool trySendToExistingInstance(const QStringList& args) {
    QLocalSocket sock;
    sock.connectToServer(kSocketKey);
    if (!sock.waitForConnected(150)) return false;
    QByteArray payload = args.join('\n').toUtf8();
    sock.write(payload);
    sock.flush();
    sock.waitForBytesWritten(100);
    sock.disconnectFromServer();
    return true;
}

void installLocalServer(navplayer::App& app) {
    auto* server = new QLocalServer(&app);
    QLocalServer::removeServer(kSocketKey);          // clean stale lock
    if (!server->listen(kSocketKey)) return;
    QObject::connect(server, &QLocalServer::newConnection, [server, &app] {
        if (auto* c = server->nextPendingConnection()) {
            QObject::connect(c, &QLocalSocket::readyRead, [c, &app] {
                auto data = QString::fromUtf8(c->readAll());
                app.handleSecondInstance(data.split('\n', Qt::SkipEmptyParts));
                c->deleteLater();
            });
        }
    });
}

int runPing(const QString& url, const QString& user, const QString& password) {
    int rc = 1;
    int argc = 0;
    char**  argv = nullptr;
    QCoreApplication core(argc, argv);

    navplayer::subsonic::ServerProfile profile;
    profile.url      = url;
    profile.user     = user;
    profile.password = password;
    profile.client   = QStringLiteral("NavPlayer-CLI");

    navplayer::subsonic::SubsonicClient client;
    QObject::connect(&client, &navplayer::subsonic::SubsonicClient::pingFinished,
                     [&rc](bool ok, const QString& version, const QString& error) {
        QTextStream out(stdout);
        if (ok) {
            out << "OK  server version=" << version << '\n';
            rc = 0;
        } else {
            out << "FAIL  " << error << '\n';
            rc = 2;
        }
        QCoreApplication::exit(rc);
    });

    QTimer::singleShot(0, [&] { client.ping(profile); });
    QCoreApplication::exec();
    return rc;
}

} // anonymous

int main(int argc, char* argv[]) {
    QCoreApplication::setApplicationName("NavPlayer");
    QCoreApplication::setOrganizationName("NavPlayer");
    QCoreApplication::setApplicationVersion("0.1.0");

    // ---- CLI parse first; --ping does not start the GUI ----------------
    QStringList rawArgs;
    rawArgs.reserve(argc);
    for (int i = 0; i < argc; ++i) rawArgs << QString::fromLocal8Bit(argv[i]);

    QCommandLineParser cli;
    cli.setApplicationDescription("NavPlayer — Navidrome (Subsonic) client");
    cli.addHelpOption();
    cli.addVersionOption();
    QCommandLineOption pingOpt({"p", "ping"},   "Ping a Subsonic server and exit.", "url");
    QCommandLineOption userOpt({"u", "user"},   "Username for --ping.", "user");
    QCommandLineOption passOpt({"P", "pass"},   "Password for --ping (insecure: prefer NAV_PASS env).", "pass");
    cli.addOption(pingOpt);
    cli.addOption(userOpt);
    cli.addOption(passOpt);
    cli.process(rawArgs);

    if (cli.isSet(pingOpt)) {
        QString password = cli.value(passOpt);
        if (password.isEmpty())
            password = QString::fromLocal8Bit(qgetenv("NAV_PASS"));
        return runPing(cli.value(pingOpt), cli.value(userOpt), password);
    }

    // ---- Single-instance ----------------------------------------------
    if (trySendToExistingInstance(rawArgs)) {
        std::cerr << "navplayer is already running; raising existing window.\n";
        return 0;
    }

    QApplication qapp(argc, argv);
    QApplication::setQuitOnLastWindowClosed(false);  // tray keeps us alive
    QApplication::setApplicationDisplayName("NavPlayer");

    navplayer::App app;
    installLocalServer(app);
    if (int rc = app.run(); rc != 0) return rc;
    return QApplication::exec();
}
