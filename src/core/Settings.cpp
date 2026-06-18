// src/core/Settings.cpp
#include "Settings.h"
#include <QJsonDocument>

namespace navplayer {

Settings::Settings(QObject* parent) : QObject(parent) {}

QString Settings::theme() const             { return m_s.value("theme",      "Dark").toString(); }
void    Settings::setTheme(const QString& v){ if (v==theme()) return; m_s.setValue("theme", v); emit themeChanged(); }

QString Settings::visualizer() const             { return m_s.value("visualizer", "Bars").toString(); }
void    Settings::setVisualizer(const QString& v){ if (v==visualizer()) return; m_s.setValue("visualizer", v); emit visualizerChanged(); }

int  Settings::cacheCapMB() const   { return m_s.value("cacheCapMB", 2048).toInt(); }
void Settings::setCacheCapMB(int v) { if (v==cacheCapMB()) return; m_s.setValue("cacheCapMB", v); emit cacheCapMBChanged(); }

int  Settings::activeServerId() const   { return m_s.value("activeServerId", -1).toInt(); }
void Settings::setActiveServerId(int v) { if (v==activeServerId()) return; m_s.setValue("activeServerId", v); emit activeServerIdChanged(); }

QJsonObject Settings::customTheme() const {
    auto raw = m_s.value("customTheme").toString();
    if (raw.isEmpty()) return {};
    return QJsonDocument::fromJson(raw.toUtf8()).object();
}
void Settings::setCustomTheme(const QJsonObject& v) {
    m_s.setValue("customTheme", QString::fromUtf8(QJsonDocument(v).toJson(QJsonDocument::Compact)));
    emit customThemeChanged();
}

int  Settings::activeEqProfileId() const   { return m_s.value("activeEqProfileId", 1).toInt(); }
void Settings::setActiveEqProfileId(int v) { if (v==activeEqProfileId()) return; m_s.setValue("activeEqProfileId", v); emit activeEqProfileIdChanged(); }

bool Settings::eqEnabled() const   { return m_s.value("eqEnabled", false).toBool(); }
void Settings::setEqEnabled(bool v){ if (v==eqEnabled()) return; m_s.setValue("eqEnabled", v); emit eqEnabledChanged(); }

} // namespace navplayer
