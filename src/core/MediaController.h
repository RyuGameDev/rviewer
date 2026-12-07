#pragma once
#include <QObject>
#include <QSize>
#include <QUrl>
class ImageLoader;
class MpvController;
class Playlist;
class ViewerWindow;
class Settings;

class MediaController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString kind READ kind NOTIFY changed)
    Q_PROPERTY(QString path READ path NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(int angle READ angle NOTIFY changed)
    Q_PROPERTY(QSize pixels READ pixels NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
public:
    MediaController(Settings &, Playlist &, ImageLoader &, MpvController &, ViewerWindow &);
    QString kind() const { return m_kind; }
    QString path() const { return m_path; }
    QString name() const;
    QString error() const { return m_error; }
    int angle() const { return m_angle; }
    QSize pixels() const { return m_pixels; }
    bool busy() const { return m_busy; }
    Q_INVOKABLE void openFiles();
    Q_INVOKABLE void drop(const QList<QUrl> &urls);
    Q_INVOKABLE void rotate(int quarterTurns);
    Q_INVOKABLE void openLocation();
    Q_INVOKABLE void copyPath();
    Q_INVOKABLE void defaultApps();
    Q_INVOKABLE void openSubtitle();
signals:
    void changed();
    void notice(QString text);
private:
    void select(const QString &path);
    void fail(const QString &message);
    void dimensions(QSize size);
    QStringList choose(const QString &title,const QString &filter,bool multiple);
    Settings &m_settings;
    Playlist &m_playlist;
    ImageLoader &m_images;
    MpvController &m_player;
    ViewerWindow &m_window;
    QString m_kind="empty", m_path, m_error;
    QSize m_pixels;
    int m_angle=0;
    bool m_busy=false;
};
