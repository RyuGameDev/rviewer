#pragma once
#include <QImage>
#include <QQuickItem>
#include <QThread>
#include <QTimer>
#include <atomic>

class ImageWorker;
class ImageLoader : public QObject {
    Q_OBJECT
public:
    explicit ImageLoader(QObject *parent = nullptr);
    ~ImageLoader() override;
    void open(const QString &path);
    void clear();
    const QImage &frame() const { return m_frame; }
signals:
    void frameChanged();
    void opened(QSize orientedPixels);
    void failed(QString message);
private:
    friend class ImageWorker;
    QThread m_thread;
    ImageWorker *m_worker;
    std::atomic<quint64> m_serial{0};
    QTimer m_next;
    QImage m_frame;
};

class ImageSurface : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(ImageLoader *source READ source WRITE setSource NOTIFY sourceChanged)
public:
    explicit ImageSurface(QQuickItem *parent = nullptr);
    ImageLoader *source() const { return m_source; }
    void setSource(ImageLoader *source);
signals:
    void sourceChanged();
protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
private:
    ImageLoader *m_source = nullptr;
};
