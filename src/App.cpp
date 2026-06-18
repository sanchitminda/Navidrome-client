// src/App.cpp
#include "App.h"

#include "core/Settings.h"
#include "core/Db.h"
#include "subsonic/SubsonicClient.h"
#include "library/ServerManager.h"
#include "library/LibraryModel.h"
#include "library/PlaylistModel.h"
#include "library/SearchModel.h"
#include "audio/AudioEngine.h"
#include "audio/EqProfileStore.h"
#include "audio/FftAnalyzer.h"
#include "cache/TrackCache.h"
#include "cache/ArtCache.h"
#include "playback/PlayQueue.h"
#ifdef NAVPLAYER_HAS_MPRIS
#  include "playback/Mpris.h"
#endif

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QIcon>
#include <QQuickStyle>

namespace navplayer {

App::App(QObject* parent) : QObject(parent) {}
App::~App() = default;

int App::run() {
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    m_settings    = std::make_unique<Settings>();
    m_db          = std::make_unique<Db>();
    m_db->open();

    m_artCache    = std::make_unique<cache::ArtCache>();
    m_trackCache  = std::make_unique<cache::TrackCache>(m_db.get(), m_settings.get());
    m_subsonic    = std::make_unique<subsonic::SubsonicClient>(m_artCache.get());
    m_servers     = std::make_unique<library::ServerManager>(m_db.get(),
                                                             m_settings.get(),
                                                             m_subsonic.get());
    // Let the Subsonic client resolve "the active server" without QML having
    // to marshal ServerProfile across the boundary.
    m_subsonic->setActiveProfileProvider([this]{ return m_servers->activeProfile(); });
    m_libModel      = std::make_unique<library::LibraryModel>(m_subsonic.get());
    m_playlistModel = std::make_unique<library::PlaylistModel>(m_subsonic.get());
    m_searchModel   = std::make_unique<library::SearchModel>(m_subsonic.get());

    m_queue       = std::make_unique<playback::PlayQueue>();
    m_eqProfiles  = std::make_unique<audio::EqProfileStore>(m_db.get());
    m_audio       = std::make_unique<audio::AudioEngine>(m_subsonic.get(),
                                                         m_trackCache.get(),
                                                         m_queue.get());
    m_fft         = std::make_unique<audio::FftAnalyzer>(m_audio->tap());
    m_eqProfiles->seedBuiltinsIfEmpty();

#ifdef NAVPLAYER_HAS_MPRIS
    m_mpris = std::make_unique<playback::Mpris>(m_audio.get(), m_queue.get());
#endif

    buildTray();
    loadQml();
    return 0;
}

void App::buildTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;
    m_trayMenu = new QMenu;

    auto* aPlay = m_trayMenu->addAction(tr("Play / Pause"));
    auto* aNext = m_trayMenu->addAction(tr("Next"));
    auto* aPrev = m_trayMenu->addAction(tr("Previous"));
    m_trayMenu->addSeparator();
    auto* aShow = m_trayMenu->addAction(tr("Show Main Window"));
    auto* aMini = m_trayMenu->addAction(tr("Toggle Mini-Player"));
    m_trayMenu->addSeparator();
    auto* aQuit = m_trayMenu->addAction(tr("Quit"));

    connect(aPlay, &QAction::triggered, m_audio.get(), &audio::AudioEngine::togglePlayPause);
    connect(aNext, &QAction::triggered, m_audio.get(), &audio::AudioEngine::next);
    connect(aPrev, &QAction::triggered, m_audio.get(), &audio::AudioEngine::previous);
    connect(aShow, &QAction::triggered, this, [this] {
        if (m_engine)
            QMetaObject::invokeMethod(m_engine.get(), "showMainWindow",
                                       Qt::QueuedConnection);
    });
    connect(aMini, &QAction::triggered, this, [this] {
        if (m_engine)
            QMetaObject::invokeMethod(m_engine.get(), "toggleMiniPlayer",
                                       Qt::QueuedConnection);
    });
    connect(aQuit, &QAction::triggered, this, &App::quitApp);

    m_tray = new QSystemTrayIcon(this);
    // Use the system theme's media icon as a sensible default; the project
    // can ship its own at resources/icons/tray.png and add a .qrc later.
    m_tray->setIcon(QIcon::fromTheme("media-playback-start",
                                       QIcon(":/icons/tray.png")));
    m_tray->setContextMenu(m_trayMenu);
    m_tray->setToolTip(QStringLiteral("NavPlayer"));
    connect(m_tray, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger && m_engine)
            QMetaObject::invokeMethod(m_engine.get(), "showMainWindow",
                                       Qt::QueuedConnection);
    });
    m_tray->show();
}

void App::loadQml() {
    m_engine = std::make_unique<QQmlApplicationEngine>();
    auto* ctx = m_engine->rootContext();
    ctx->setContextProperty("App",            this);
    ctx->setContextProperty("Settings",       m_settings.get());
    ctx->setContextProperty("Servers",        m_servers.get());
    ctx->setContextProperty("Library",        m_libModel.get());
    ctx->setContextProperty("Playlists",      m_playlistModel.get());
    ctx->setContextProperty("Search",         m_searchModel.get());
    ctx->setContextProperty("Audio",          m_audio.get());
    ctx->setContextProperty("Queue",          m_queue.get());
    ctx->setContextProperty("Fft",            m_fft.get());
    ctx->setContextProperty("EqProfiles",     m_eqProfiles.get());
    ctx->setContextProperty("Subsonic",       m_subsonic.get());

    // Push the active server into models in C++ — ServerProfile is a plain
    // struct, not QML-marshallable, so doing this here is simpler than
    // exposing it across the QML boundary.
    auto pushActive = [this] {
        const auto p = m_servers->activeProfile();
        m_libModel->setServer(p);
        m_playlistModel->setServer(p);
        m_searchModel->setServer(p);
        m_queue->setActiveServer(p);
    };
    connect(m_servers.get(), &library::ServerManager::activeChanged, this, pushActive);
    pushActive();

    m_engine->loadFromModule("NavPlayer", "Main");
    if (m_engine->rootObjects().isEmpty()) {
        qFatal("Failed to load Main.qml");
    }
}

void App::handleSecondInstance(const QStringList& /*args*/) {
    if (m_engine)
        QMetaObject::invokeMethod(m_engine.get(), "showMainWindow",
                                   Qt::QueuedConnection);
}

void App::quitApp() {
    if (m_tray) m_tray->hide();
    QApplication::quit();
}

} // namespace navplayer
