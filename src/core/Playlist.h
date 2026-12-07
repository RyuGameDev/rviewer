#pragma once
#include <QObject>
#include <QFutureWatcher>
#include <QStringList>

class Playlist : public QObject {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int index READ index NOTIFY changed)
public:
    explicit Playlist(QObject *parent = nullptr) : QObject(parent) {}
    ~Playlist() override;
    static QStringList imageTypes();
    static QStringList videoTypes();
    static QStringList extensions();
    int count() const { return int(m_files.size()); }
    int index() const { return m_index; }
    QString current() const { return m_files.value(m_index); }
    void open(QStringList paths);
    Q_INVOKABLE void step(int direction);
signals:
    void selected(QString path);
    void changed();
private:
    QFutureWatcher<QStringList> *m_scan = nullptr;
    QStringList m_files;
    int m_index = 0;
};
