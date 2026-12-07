#pragma once
#include <QObject>
#include <QPoint>
#include <QSettings>
#include <QVariantMap>

class Settings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap values READ values NOTIFY changed)
    Q_PROPERTY(QVariantList shortcuts READ shortcuts NOTIFY shortcutsChanged)
public:
    explicit Settings(QObject *parent = nullptr);
    QVariantMap values() const { return m_values; }
    QVariant value(const QString &key) const { return m_values.value(key); }
    QVariantList shortcuts() const;
    Q_INVOKABLE void set(const QString &key, const QVariant &value);
    Q_INVOKABLE QString setShortcut(const QString &id, const QString &sequence);
    Q_INVOKABLE void restoreDefaults();
    QPoint savedCenter(QPoint fallback) const;
    void saveCenter(QPoint center);
    double position(const QString &path) const;
    void savePosition(const QString &path, double time, double duration);
signals:
    void changed();
    void updated(const QString &key);
    void shortcutsChanged();
private:
    QSettings m_store;
    QVariantMap m_values;
    QVariantMap m_keys;
};
