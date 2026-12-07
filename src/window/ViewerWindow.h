#pragma once
#include <QQuickView>
#include <optional>
class Settings;
class ViewerWindow : public QQuickView {
    Q_OBJECT
    Q_PROPERTY(bool full READ full NOTIFY fullChanged)
public:
    explicit ViewerWindow(Settings &settings);
    void prepare();
    bool full() const { return visibility() == FullScreen; }
    void setMediaSize(QSize pixels);
    void savePosition();
    QRect historyBounds() const;
    void restoreHistoryBounds(QRect bounds);
    Q_INVOKABLE void fit(bool original = false);
    Q_INVOKABLE void wheel(double steps);
    Q_INVOKABLE void toggleFullscreen();
    Q_INVOKABLE void moveMedia();
    Q_INVOKABLE void minimize() { showMinimized(); }
    Q_INVOKABLE void closeViewer() { close(); }
signals:
    void closed();
    void fullChanged();
    void pointerMoved();
    void imageViewReset();
protected:
    void closeEvent(QCloseEvent *event) override;
    bool event(QEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
private:
    void applyOnTop();
    void applyMediaGeometry(bool original = false);
    void applyPendingGeometry();
    QRect workArea() const;
    Settings &m_settings;
    QSize m_mediaSize;
    QSize m_manualSize;
    std::optional<bool> m_pendingOriginalSize;
    QPointF m_pointer{-1e9,-1e9};
    QRect m_restore;
    QPoint m_fullscreenCenter;
    QRect m_dragBounds;
    bool m_settingMediaGeometry = false;
    bool m_resizing = false;
};
