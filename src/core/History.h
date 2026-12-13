#pragma once
#include <QObject>
#include <QRect>
#include <QSqlDatabase>
#include <QVariantList>

class History : public QObject {
    Q_OBJECT
public:
    explicit History(const QString &directory);
    ~History() override;

    QString databasePath() const { return m_db.databaseName(); }
    struct View { QRect bounds; int angle = 0; qint64 visit = 0; };
    qint64 record(const QString &path, View view);
    View view(const QString &path) const;
    Q_INVOKABLE QVariantList entries(const QString &day = {}) const;
    Q_INVOKABLE QString dayLabel(const QString &day) const;
    Q_INVOKABLE bool remove(const QString &path);
    Q_INVOKABLE bool clearDay(const QString &day);
    Q_INVOKABLE bool clear();

signals:
    void storageError(QString message) const;

private:
    QSqlDatabase m_db;
};
