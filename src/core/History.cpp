#include "History.h"
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

History::History(const QString &directory)
    : m_db(QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString())) {
    m_db.setDatabaseName(QDir(directory).filePath("history.sqlite"));
    m_db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=3000");
    if (!QDir().mkpath(directory) || !m_db.open()) return;
#ifdef Q_OS_WIN
    const QString collation = "COLLATE NOCASE";
#else
    const QString collation;
#endif
    QSqlQuery query(m_db);
    if (!query.exec("PRAGMA foreign_keys=ON")) qWarning() << query.lastError();
    if (!query.exec("CREATE TABLE IF NOT EXISTS history (visit INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "path TEXT " + collation + " UNIQUE NOT NULL, viewed INTEGER NOT NULL,"
                    "x INTEGER, y INTEGER, w INTEGER, h INTEGER, angle INTEGER)"))
        qWarning() << query.lastError();
    if (!query.exec("CREATE TABLE IF NOT EXISTS history_thumbnails (visit INTEGER PRIMARY KEY "
                    "REFERENCES history(visit) ON DELETE CASCADE, png BLOB NOT NULL)"))
        qWarning() << query.lastError();
}

History::~History() {
    const auto name = m_db.connectionName();
    m_db = {};
    QSqlDatabase::removeDatabase(name);
}

qint64 History::record(const QString &path, View view) {
    QSqlQuery query(m_db);
    // A new visit ID prevents an older open window from overwriting or reviving this entry.
    query.prepare("INSERT OR REPLACE INTO history(path,viewed,x,y,w,h,angle) VALUES(?,?,?,?,?,?,?)");
    query.addBindValue(path);
    query.addBindValue(QDateTime::currentMSecsSinceEpoch());
    for (int value : {view.bounds.x(),view.bounds.y(),view.bounds.width(),view.bounds.height(),view.angle})
        query.addBindValue(value);
    if (query.exec()) return query.lastInsertId().toLongLong();
    emit storageError("Could not save viewing history.");
    return 0;
}

void History::updateView(qint64 visit, View view) {
    if (!visit || view.bounds.isEmpty()) return;
    QSqlQuery query(m_db);
    query.prepare("UPDATE history SET x=?,y=?,w=?,h=?,angle=? WHERE visit=?");
    for (int value : {view.bounds.x(),view.bounds.y(),view.bounds.width(),view.bounds.height(),view.angle})
        query.addBindValue(value);
    query.addBindValue(visit);
    if (!query.exec()) emit storageError("Could not save the window position.");
}

History::View History::view(const QString &path) const {
    QSqlQuery query(m_db);
    query.prepare("SELECT x,y,w,h,angle FROM history WHERE path=?");
    query.addBindValue(path);
    if (!query.exec() || !query.next()) return {};
    return {{query.value(0).toInt(),query.value(1).toInt(),query.value(2).toInt(),query.value(3).toInt()},
            query.value(4).toInt()};
}

QVariantList History::entries() const {
    QSqlQuery query(m_db);
    QVariantList result;
    if (!query.exec("SELECT path,viewed,visit FROM history ORDER BY viewed DESC,visit DESC")) {
        emit storageError("Could not read viewing history.");
        return result;
    }
    const QLocale locale;
    while (query.next()) {
        const QFileInfo file(query.value(0).toString());
        const auto viewed = QDateTime::fromMSecsSinceEpoch(query.value(1).toLongLong()).toLocalTime();
        result.append(QVariantMap{{"path",file.filePath()},{"name",file.fileName()},
            {"preview","image://history/" + query.value(2).toString()},{"extension",file.suffix().toUpper()},
            {"folder",QDir::toNativeSeparators(file.absolutePath())},
            {"day",locale.toString(viewed.date(),QLocale::LongFormat)},
            {"time",locale.toString(viewed.time(),QLocale::ShortFormat)}});
    }
    return result;
}

bool History::remove(const QString &path) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM history WHERE path=?");
    query.addBindValue(path);
    if (query.exec()) return true;
    emit storageError("Could not remove the history entry.");
    return false;
}

bool History::clear() {
    QSqlQuery query(m_db);
    if (query.exec("DELETE FROM history")) return true;
    emit storageError("Could not clear viewing history.");
    return false;
}
