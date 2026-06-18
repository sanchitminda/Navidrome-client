// src/audio/EqProfileStore.h
//
// CRUD over the eq_profiles SQLite table, plus a built-in seeder for the ten
// canonical presets. Surfaces a Q_PROPERTY list of profiles for QML, and
// returns gain arrays for AudioEngine to apply.

#pragma once

#include <QObject>
#include <QAbstractListModel>
#include <QVariant>
#include <QVariantList>
#include <QString>

namespace navplayer { class Db; }

namespace navplayer::audio {

class EqProfileStore : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles { IdRole = Qt::UserRole + 1, NameRole, KindRole, IsBuiltinRole, GainsRole };

    explicit EqProfileStore(Db* db, QObject* parent = nullptr);

    int rowCount(const QModelIndex& = {}) const override { return m_rows.size(); }
    QVariant data(const QModelIndex& idx, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /// Inserts the standard set of profiles if the table is empty.
    void seedBuiltinsIfEmpty();

    Q_INVOKABLE QVariantList gainsFor(int profileId) const;
    Q_INVOKABLE int saveProfile(const QString& name, const QVariantList& gainsDb,
                                 int existingId = -1);
    Q_INVOKABLE bool deleteProfile(int profileId);
    Q_INVOKABLE void refresh();

signals:
    void profileSaved(int id);

private:
    struct Row {
        int id; QString name; QString kind; bool builtin; QVariantList gains;
    };
    Db*           m_db;
    QList<Row>    m_rows;
};

} // namespace navplayer::audio
