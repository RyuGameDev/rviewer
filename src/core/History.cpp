#include "History.h"
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

namespace {
// Match the local calendar dates shown in the list, including 23- and 25-hour days.
bool bindDay(QSqlQuery &query, const QString &day) {
    const auto date = QDate::fromString(day, Qt::ISODate);
    const auto start = date.startOfDay();
    const auto end = date.addDays(1).startOfDay();
    if (!start.isValid() || !end.isValid()) return false;
    query.addBindValue(start.toMSecsSinceEpoch());
    query.addBindValue(end.toMSecsSinceEpoch());
    return true;
}
}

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
    // Closing a viewer must not revive an entry deleted while it was open.
    query.prepare("INSERT OR REPLACE INTO history(path,viewed,x,y,w,h,angle) "
                  "SELECT ?,?,?,?,?,?,? WHERE ?=0 OR EXISTS(SELECT 1 FROM history WHERE visit=?)");
    query.addBindValue(path);
    query.addBindValue(QDateTime::currentMSecsSinceEpoch());
    for (int value : {view.bounds.x(),view.bounds.y(),view.bounds.width(),view.bounds.height(),view.angle})
        query.addBindValue(value);
    query.addBindValue(view.visit);
    query.addBindValue(view.visit);
    if (query.exec()) return query.numRowsAffected() ? query.lastInsertId().toLongLong() : 0;
    emit storageError("Could not save viewing history.");
    return 0;
}

History::View History::view(const QString &path) const {
    QSqlQuery query(m_db);
    query.prepare("SELECT x,y,w,h,angle,visit FROM history WHERE path=?");
    query.addBindValue(path);
    if (!query.exec() || !query.next()) return {};
    return {{query.value(0).toInt(),query.value(1).toInt(),query.value(2).toInt(),query.value(3).toInt()},
            query.value(4).toInt(),query.value(5).toLongLong()};
}

QVariantList History::entries(const QString &day) const {
    QSqlQuery query(m_db);
    QVariantList result;
    QString sql = "SELECT path,viewed,visit FROM history";
    if (!day.isEmpty()) sql += " WHERE viewed>=? AND viewed<?";
    if (!query.prepare(sql + " ORDER BY viewed DESC,visit DESC") ||
        (!day.isEmpty() && !bindDay(query,day)) || !query.exec()) {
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
            {"day",viewed.date().toString(Qt::ISODate)},
            {"time",locale.toString(viewed.time(),QLocale::ShortFormat)}});
    }
    return result;
}

QString History::dayLabel(const QString &day) const {
    return QLocale().toString(QDate::fromString(day,Qt::ISODate),QLocale::LongFormat);
}

bool History::remove(const QString &path) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM history WHERE path=?");
    query.addBindValue(path);
    if (query.exec()) return true;
    emit storageError("Could not remove the history entry.");
    return false;
}

bool History::clearDay(const QString &day) {
    QSqlQuery query(m_db);
    if (query.prepare("DELETE FROM history WHERE viewed>=? AND viewed<?") &&
        bindDay(query,day) && query.exec()) return true;
    emit storageError("Could not clear viewing history for this date.");
    return false;
}

bool History::clear() {
    QSqlQuery query(m_db);
    if (query.exec("DELETE FROM history")) return true;
    emit storageError("Could not clear viewing history.");
    return false;
}
