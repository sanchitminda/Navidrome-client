// src/core/Settings.h
#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include <QJsonObject>

namespace navplayer {

/// Application-wide preferences. Values surface as Q_PROPERTY so QML can bind
/// directly. Persistence is via QSettings (INI on Linux, registry on Windows).
class Settings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString theme         READ theme         WRITE setTheme         NOTIFY themeChanged)
    Q_PROPERTY(QString visualizer    READ visualizer    WRITE setVisualizer    NOTIFY visualizerChanged)
    Q_PROPERTY(int     cacheCapMB    READ cacheCapMB    WRITE setCacheCapMB    NOTIFY cacheCapMBChanged)
    Q_PROPERTY(int     activeServerId READ activeServerId WRITE setActiveServerId NOTIFY activeServerIdChanged)
    Q_PROPERTY(QJsonObject customTheme READ customTheme WRITE setCustomTheme   NOTIFY customThemeChanged)
    Q_PROPERTY(int     activeEqProfileId READ activeEqProfileId WRITE setActiveEqProfileId NOTIFY activeEqProfileIdChanged)
    Q_PROPERTY(bool    eqEnabled     READ eqEnabled     WRITE setEqEnabled     NOTIFY eqEnabledChanged)
public:
    explicit Settings(QObject* parent = nullptr);

    QString  theme()             const;
    void     setTheme(const QString&);
    QString  visualizer()        const;
    void     setVisualizer(const QString&);
    int      cacheCapMB()        const;
    void     setCacheCapMB(int);
    int      activeServerId()    const;
    void     setActiveServerId(int);
    QJsonObject customTheme()    const;
    void     setCustomTheme(const QJsonObject&);
    int      activeEqProfileId() const;
    void     setActiveEqProfileId(int);
    bool     eqEnabled()         const;
    void     setEqEnabled(bool);

signals:
    void themeChanged();
    void visualizerChanged();
    void cacheCapMBChanged();
    void activeServerIdChanged();
    void customThemeChanged();
    void activeEqProfileIdChanged();
    void eqEnabledChanged();

private:
    QSettings m_s;
};

} // namespace navplayer
