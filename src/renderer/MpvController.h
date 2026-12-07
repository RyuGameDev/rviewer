#pragma once
#include <QObject>
#include <QSize>
#include <QVariantList>
#include <atomic>
#include <mpv/client.h>
class Settings;

class MpvController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool paused READ paused NOTIFY stateChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY stateChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY stateChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY stateChanged)
    Q_PROPERTY(double volume READ volume NOTIFY stateChanged)
    Q_PROPERTY(double speed READ speed NOTIFY stateChanged)
    Q_PROPERTY(QString decoder READ decoder NOTIFY stateChanged)
    Q_PROPERTY(QString codec READ codec NOTIFY stateChanged)
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
public:
    explicit MpvController(Settings &settings);
    ~MpvController() override;
    quint64 renderEpoch() const { return m_renderEpoch; }
    mpv_handle *handle() const { return m_handle; }
    void open(const QString &path);
    void stop();
    void savePosition();
    void scaling(QString mode);
    void renderReady(quint64 epoch, bool ready);
    void renderFailed(quint64 epoch, QString message);
    void requestFrame();
    bool loaded() const { return m_loaded; }
    bool paused() const { return m_paused; }
    bool muted() const { return m_muted; }
    double volume() const { return m_volume; }
    double speed() const { return m_speed; }
    double position() const { return m_position; }
    double duration() const { return m_duration; }
    QString decoder() const { return m_decoder; }
    QString codec() const { return m_codec; }
    QVariantList tracks() const { return m_tracks; }
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void seek(double seconds, bool relative);
    Q_INVOKABLE void setVolume(double value);
    Q_INVOKABLE void setSpeed(double value);
    Q_INVOKABLE void selectTrack(const QString &type, int id);
    void addSubtitle(const QString &path);
signals:
    void stateChanged();
    void positionChanged();
    void tracksChanged();
    void videoSize(QSize size);
    void failed(QString message);
    void notice(QString message);
    void frameRequested();
private:
    bool initialize();
    void drain();
    void pump();
    void property(const mpv_event_property &event);
    void command(const QList<QByteArray> &args, quint64 id = 0);
    void setNumber(const char *name, double value);
    static void wakeup(void *data);
    Settings &m_settings;
    mpv_handle *m_handle = nullptr;
    std::atomic_bool m_eventsQueued{false}, m_frameQueued{false};
    bool m_ready=false, m_busy=false, m_started=false, m_stopping=false;
    bool m_loaded=false, m_paused=true, m_muted=false, m_atEnd=false;
    quint64 m_wanted=0, m_playing=0, m_renderEpoch=0;
    QString m_path, m_decoder, m_codec, m_scale="fit";
    double m_position=0, m_duration=0, m_volume=75, m_speed=1, m_lastSave=0;
    QSize m_size;
    QVariantList m_tracks;
};
