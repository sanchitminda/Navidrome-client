// src/App.h
#pragma once

#include <QObject>
#include <memory>

class QQmlApplicationEngine;
class QSystemTrayIcon;
class QMenu;

namespace navplayer {

class Settings;
class Db;
namespace subsonic { class SubsonicClient; }
namespace library  { class ServerManager; class LibraryModel;
                     class PlaylistModel;  class SearchModel; }
namespace audio    { class AudioEngine; class EqProfileStore; class FftAnalyzer; }
namespace cache    { class TrackCache;  class ArtCache; }
namespace playback { class PlayQueue;
#ifdef NAVPLAYER_HAS_MPRIS
                     class Mpris;
#endif
}

/// Top-level application controller.
/// Owns the long-lived singletons, wires QML context properties, and manages
/// the tray icon plus the togglable mini-player window.
class App : public QObject {
    Q_OBJECT
public:
    explicit App(QObject* parent = nullptr);
    ~App() override;

    /// Returns 0 on normal launch, non-zero if --ping smoke test ran.
    int run();

    /// Handle a CLI invocation forwarded from a second instance.
    void handleSecondInstance(const QStringList& args);

private:
    void buildTray();
    void loadQml();
    void quitApp();

    std::unique_ptr<Settings>                    m_settings;
    std::unique_ptr<Db>                          m_db;
    std::unique_ptr<cache::ArtCache>             m_artCache;
    std::unique_ptr<cache::TrackCache>           m_trackCache;
    std::unique_ptr<subsonic::SubsonicClient>    m_subsonic;
    std::unique_ptr<library::ServerManager>      m_servers;
    std::unique_ptr<library::LibraryModel>       m_libModel;
    std::unique_ptr<library::PlaylistModel>      m_playlistModel;
    std::unique_ptr<library::SearchModel>        m_searchModel;
    std::unique_ptr<playback::PlayQueue>         m_queue;
    std::unique_ptr<audio::AudioEngine>          m_audio;
    std::unique_ptr<audio::EqProfileStore>       m_eqProfiles;
    std::unique_ptr<audio::FftAnalyzer>          m_fft;
#ifdef NAVPLAYER_HAS_MPRIS
    std::unique_ptr<playback::Mpris>             m_mpris;
#endif

    std::unique_ptr<QQmlApplicationEngine>       m_engine;
    QSystemTrayIcon*                             m_tray = nullptr;
    QMenu*                                       m_trayMenu = nullptr;
};

} // namespace navplayer
