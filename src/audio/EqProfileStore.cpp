// src/audio/EqProfileStore.cpp
#include "EqProfileStore.h"

#include "../core/Db.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonArray>

namespace navplayer::audio {

namespace {

struct Builtin { const char* name; QList<double> gains; };

// Ten bands at 31, 62, 125, 250, 500, 1k, 2k, 4k, 8k, 16k Hz.
static const QList<Builtin> kBuiltins = {
    {"Flat",         { 0,  0,  0,  0,  0,  0,  0,  0,  0,  0}},
    {"Bass Boost",   { 6,  5,  4,  2,  0,  0,  0,  0,  0,  0}},
    {"Treble Boost", { 0,  0,  0,  0,  0,  1,  3,  4,  5,  6}},
    {"Vocal",        {-3, -2, -1,  1,  3,  4,  4,  2,  0, -1}},
    {"Rock",         { 5,  3,  1, -1,  0,  1,  3,  4,  5,  4}},
    {"Jazz",         { 4,  3,  1, -1, -1,  0,  1,  2,  3,  3}},
    {"Classical",    { 5,  4,  3,  2, -1, -1,  0,  2,  3,  4}},
    {"Electronic",   { 5,  4,  1,  0, -1,  1,  0,  1,  4,  5}},
    {"Hip-Hop",      { 6,  5,  3,  3,  1,  0,  1,  2,  3,  3}},
    {"Acoustic",     { 4,  4,  3,  1,  2,  2,  3,  3,  3,  3}},
};

QString gainsToJson(const QList<double>& g) {
    QJsonArray a;
    for (double v : g) a.append(v);
    return QString::fromUtf8(QJsonDocument(a).toJson(QJsonDocument::Compact));
}

QVariantList jsonToGains(const QString& json) {
    auto arr = QJsonDocument::fromJson(json.toUtf8()).array();
    QVariantList out;
    for (const auto& v : arr) out.append(v.toDouble());
    return out;
}

} // anonymous

EqProfileStore::EqProfileStore(Db* db, QObject* parent)
    : QAbstractListModel(parent), m_db(db) {
    refresh();
}

QHash<int, QByteArray> EqProfileStore::roleNames() const {
    return {
        {IdRole,        "profileId"},
        {NameRole,      "name"},
        {KindRole,      "kind"},
        {IsBuiltinRole, "isBuiltin"},
        {GainsRole,     "gains"},
    };
}

QVariant EqProfileStore::data(const QModelIndex& idx, int role) const {
    if (!idx.isValid() || idx.row() >= m_rows.size()) return {};
    const auto& r = m_rows[idx.row()];
    switch (role) {
        case IdRole:        return r.id;
        case NameRole:      return r.name;
        case KindRole:      return r.kind;
        case IsBuiltinRole: return r.builtin;
        case GainsRole:     return r.gains;
    }
    return {};
}

void EqProfileStore::seedBuiltinsIfEmpty() {
    QSqlQuery q(m_db->handle());
    if (q.exec("SELECT COUNT(*) FROM eq_profiles") && q.next() && q.value(0).toInt() > 0)
        return;
    QSqlQuery ins(m_db->handle());
    ins.prepare("INSERT INTO eq_profiles (name, kind, gains_json, is_builtin) "
                "VALUES (?, 'graphic', ?, 1)");
    for (const auto& b : kBuiltins) {
        ins.bindValue(0, QString::fromLatin1(b.name));
        ins.bindValue(1, gainsToJson(b.gains));
        if (!ins.exec())
            qWarning("seed builtin %s: %s", b.name, qUtf8Printable(ins.lastError().text()));
    }
    refresh();
}

void EqProfileStore::refresh() {
    beginResetModel();
    m_rows.clear();
    QSqlQuery q(m_db->handle());
    if (q.exec("SELECT id, name, kind, is_builtin, gains_json FROM eq_profiles "
               "ORDER BY is_builtin DESC, name ASC")) {
        while (q.next()) {
            Row r;
            r.id      = q.value(0).toInt();
            r.name    = q.value(1).toString();
            r.kind    = q.value(2).toString();
            r.builtin = q.value(3).toBool();
            r.gains   = jsonToGains(q.value(4).toString());
            m_rows.append(r);
        }
    }
    endResetModel();
}

QVariantList EqProfileStore::gainsFor(int profileId) const {
    for (const auto& r : m_rows) if (r.id == profileId) return r.gains;
    return {};
}

int EqProfileStore::saveProfile(const QString& name, const QVariantList& gains,
                                 int existingId) {
    QList<double> gd;
    for (const auto& v : gains) gd.append(v.toDouble());

    QSqlQuery q(m_db->handle());
    if (existingId > 0) {
        q.prepare("UPDATE eq_profiles SET name=?, gains_json=? WHERE id=? AND is_builtin=0");
        q.addBindValue(name);
        q.addBindValue(gainsToJson(gd));
        q.addBindValue(existingId);
        if (!q.exec()) return -1;
        refresh();
        emit profileSaved(existingId);
        return existingId;
    }
    q.prepare("INSERT INTO eq_profiles (name, kind, gains_json, is_builtin) "
              "VALUES (?, 'graphic', ?, 0)");
    q.addBindValue(name);
    q.addBindValue(gainsToJson(gd));
    if (!q.exec()) return -1;
    int id = q.lastInsertId().toInt();
    refresh();
    emit profileSaved(id);
    return id;
}

bool EqProfileStore::deleteProfile(int profileId) {
    QSqlQuery q(m_db->handle());
    q.prepare("DELETE FROM eq_profiles WHERE id=? AND is_builtin=0");
    q.addBindValue(profileId);
    if (!q.exec() || q.numRowsAffected() == 0) return false;
    refresh();
    return true;
}

} // namespace navplayer::audio
