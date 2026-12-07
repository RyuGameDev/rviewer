#include "ImageLoader.h"
#include <QElapsedTimer>
#include <QImageReader>
#include <QQuickWindow>
#include <QSGSimpleTextureNode>
#include <QSGTexture>
#include <cmath>
#include <memory>

class ImageWorker : public QObject {
public:
    explicit ImageWorker(ImageLoader *owner) : gui(owner) {}
    void open(quint64 id, const QString &file) {
        if (id != gui->m_serial.load()) return;
        reader.reset(); generation = id; path = file; pass = 0;
        if (file.isEmpty()) return;
        makeReader();
        if (!reader->canRead()) { error(reader->errorString()); return; }
        // ICO directories usually list the 16 px shell icon first. Select the largest representation.
        if (reader->format().toLower() == "ico") {
            int best = 0;
            qint64 area = 0;
            const int count = reader->imageCount();
            for (int i = 0; i < count && reader->jumpToImage(i); ++i) {
                const QSize s = reader->size();
                const qint64 candidate = qint64(s.width()) * s.height();
                if (candidate > area) { area = candidate; best = i; }
            }
            reader->jumpToImage(best);
        }
        pixels = reader->size();
        if (int(reader->transformation()) & int(QImageIOHandler::TransformationRotate90)) pixels.transpose();
        first = true;
        read();
    }
    void read() {
        if (!reader || generation != gui->m_serial.load()) return;
        QElapsedTimer elapsed; elapsed.start();
        if (!reader->canRead()) {
            const int repeats = reader->loopCount();
            if (repeats >= 0 && pass >= repeats) { reader.reset(); return; }
            ++pass; makeReader();
        }
        QImage image = reader->read();
        if (image.isNull()) { error(reader->errorString()); return; }
        if (image.width() > maxEdge || image.height() > maxEdge)
            image = image.scaled(maxEdge, maxEdge, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        const QSize display = pixels.isEmpty() ? image.size() : pixels;
        const bool initial = std::exchange(first, false);
        const bool animate = reader->supportsAnimation();
        const int delay = animate ? std::max(10, reader->nextImageDelay() - int(elapsed.elapsed())) : -1;
        QMetaObject::invokeMethod(gui, [g=gui, id=generation, image=std::move(image), display, initial, delay] {
            if (g->m_serial.load() != id) return;
            g->m_frame = image;
            if (initial) emit g->opened(display);
            emit g->frameChanged();
            if (delay >= 0) g->m_next.start(delay);
        }, Qt::QueuedConnection);
        if (!animate) reader.reset();
    }
private:
    void makeReader() {
        reader = std::make_unique<QImageReader>(path);
        reader->setAutoTransform(true);
        const QSize raw = reader->size();
        if (raw.isEmpty()) return;
        const double scale = std::min({1.0, double(maxEdge) / raw.width(), double(maxEdge) / raw.height(),
            std::sqrt(16000000.0 / (double(raw.width()) * raw.height()))});
        if (scale < 1.0) reader->setScaledSize((raw * scale).expandedTo(QSize(1,1)));
    }
    void error(const QString &why) {
        reader.reset();
        QMetaObject::invokeMethod(gui, [g=gui, id=generation, why] {
            if (g->m_serial.load() == id) emit g->failed("Image decoder: " + why);
        }, Qt::QueuedConnection);
    }
    static constexpr int maxEdge = 4096;
    ImageLoader *gui;
    std::unique_ptr<QImageReader> reader;
    quint64 generation = 0;
    QString path;
    QSize pixels;
    bool first = false;
    int pass = 0;
};

ImageLoader::ImageLoader(QObject *parent) : QObject(parent), m_worker(new ImageWorker(this)) {
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    m_next.setSingleShot(true);
    connect(&m_next, &QTimer::timeout, this, [this] {
        const auto id = m_serial.load();
        QMetaObject::invokeMethod(m_worker, [this,id] { if (id == m_serial.load()) m_worker->read(); });
    });
    m_thread.start();
}
ImageLoader::~ImageLoader() { ++m_serial; m_thread.quit(); m_thread.wait(); }
void ImageLoader::open(const QString &path) {
    const quint64 id = ++m_serial;
    m_next.stop(); m_frame = {}; emit frameChanged();
    QMetaObject::invokeMethod(m_worker, [this,id,path] { m_worker->open(id, path); });
}
void ImageLoader::clear() { open({}); }

namespace {
class ImageNode : public QSGSimpleTextureNode {
public:
    qint64 key = 0;
};
}
ImageSurface::ImageSurface(QQuickItem *parent) : QQuickItem(parent) { setFlag(ItemHasContents); }
void ImageSurface::setSource(ImageLoader *source) {
    if (m_source == source) return;
    if (m_source) disconnect(m_source, nullptr, this, nullptr);
    m_source = source;
    if (source) connect(source, &ImageLoader::frameChanged, this, &QQuickItem::update);
    emit sourceChanged(); update();
}
QSGNode *ImageSurface::updatePaintNode(QSGNode *old, UpdatePaintNodeData *) {
    auto *node = static_cast<ImageNode *>(old);
    if (!m_source || m_source->frame().isNull()) { delete node; return nullptr; }
    const auto &im = m_source->frame();
    if (!node || node->key != im.cacheKey()) {
        delete node;
        auto *texture = window()->createTextureFromImage(im);
        if (!texture) return nullptr;
        node = new ImageNode;
        node->setTexture(texture); node->setOwnsTexture(true);
        node->setFiltering(QSGTexture::Linear); node->key = im.cacheKey();
    }
    node->setRect(boundingRect());
    return node;
}
