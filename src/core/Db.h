// src/core/Db.h
#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>

namespace navplayer {

/// SQLite handle, schema migrations, and a typed accessor for QSqlQuery users.
/// Lives at QStandardPaths::AppDataLocation/navplayer.db.
class Db : public QObject {
    Q_OBJECT
public:
    explicit Db(QObject* parent = nullptr);
    ~Db() override;

    /// Opens the database, creating directories and running migrations.
    bool open();

    QSqlDatabase& handle() { return m_db; }
    QString dbPath() const { return m_path; }

private:
    bool migrate();

    QSqlDatabase m_db;
    QString      m_path;
};

} // namespace navplayer
