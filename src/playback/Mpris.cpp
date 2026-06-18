// src/playback/Mpris.cpp
#ifdef NAVPLAYER_HAS_MPRIS

#include "Mpris.h"
#include "../audio/AudioEngine.h"
#include "PlayQueue.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>

namespace navplayer::playback {

namespace {

constexpr const char* kBusName    = "org.mpris.MediaPlayer2.navplayer";
constexpr const char* kObjectPath = "/org/mpris/MediaPlayer2";
constexpr const char* kPlayerIface = "org.mpris.MediaPlayer2.Player";

} // anon

Mpris::Mpris(audio::AudioEngine* engine, PlayQueue* queue, QObject* parent)
    : QObject(parent), m_engine(engine), m_queue(queue) {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) return;
    bus.registerObject(kObjectPath, this,
                       QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals);
    bus.registerService(kBusName);
    connect(m_engine, &audio::AudioEngine::stateChanged,        this, &Mpris::publishStatus);
    connect(m_engine, &audio::AudioEngine::currentTrackChanged, this, &Mpris::publishMetadata);
}

void Mpris::publishMetadata() {
    QVariantMap meta;
    meta["xesam:title"]  = m_engine->currentTrackTitle();
    meta["xesam:artist"] = QStringList{ m_engine->currentTrackArtist() };
    meta["xesam:album"]  = m_engine->currentTrackAlbum();
    QDBusMessage msg = QDBusMessage::createSignal(
        kObjectPath, "org.freedesktop.DBus.Properties", "PropertiesChanged");
    msg << QString(kPlayerIface) << QVariantMap{{"Metadata", meta}} << QStringList{};
    QDBusConnection::sessionBus().send(msg);
}

void Mpris::publishStatus() {
    QString s = m_engine->state() == audio::AudioEngine::State::Playing ? "Playing"
              : m_engine->state() == audio::AudioEngine::State::Paused  ? "Paused"
              : "Stopped";
    QDBusMessage msg = QDBusMessage::createSignal(
        kObjectPath, "org.freedesktop.DBus.Properties", "PropertiesChanged");
    msg << QString(kPlayerIface) << QVariantMap{{"PlaybackStatus", s}} << QStringList{};
    QDBusConnection::sessionBus().send(msg);
}

} // namespace navplayer::playback

#endif
