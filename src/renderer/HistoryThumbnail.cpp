#include "HistoryThumbnail.h"
#include "core/Playlist.h"
#include <QBuffer>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QImageReader>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QUuid>
#include <mpv/client.h>
#include <memory>

namespace {
constexpr int previewEdge = 144;

QImage videoFrame(const QString &path) {
    QTemporaryDir frames;
    if (!frames.isValid()) return {};
    std::unique_ptr<mpv_handle,decltype(&mpv_terminate_destroy)> mpv(mpv_create(),mpv_terminate_destroy);
    if (!mpv) return {};
    const auto output = frames.path().toUtf8();
    const std::pair<const char *,const char *> options[] = {
        {"config","no"},{"load-scripts","no"},{"ytdl","no"},{"audio","no"},{"sub","no"},
        {"autoload-files","no"},{"vo","image"},{"vo-image-format","png"},{"vo-image-outdir",output.constData()},
        {"vf","lavfi=[scale=144:144:force_original_aspect_ratio=decrease]"},{"frames","1"},{"start","10%"}
    };
    for (const auto &[name,value] : options)
        if (mpv_set_option_string(mpv.get(),name,value)<0 && qstrcmp(name,"autoload-files")!=0) return {};
    if (mpv_initialize(mpv.get())<0) return {};
    const QByteArray file = path.toUtf8();
    const char *args[] = {"loadfile",file.constData(),nullptr};
    if (mpv_command_async(mpv.get(),0,args)<0) return {};
    QElapsedTimer timeout;
    timeout.start();
    while (timeout.elapsed()<5000) {
        const auto *event=mpv_wait_event(mpv.get(),0.1);
        if (event->event_id==MPV_EVENT_END_FILE) break;
        if (event->event_id==MPV_EVENT_SHUTDOWN ||
            (event->event_id==MPV_EVENT_COMMAND_REPLY && event->error<0)) return {};
    }
    mpv.reset();
    const QDir dir(frames.path());
    const auto files=dir.entryList({"*.png"},QDir::Files);
    return files.isEmpty() ? QImage{} : QImage(dir.filePath(files.first()));
}

QImage readThumbnail(QSqlDatabase &db, qint64 visit) {
    QSqlQuery lookup(db);
    lookup.prepare("SELECT path, png FROM history LEFT JOIN history_thumbnails USING(visit) WHERE visit=?");
    lookup.addBindValue(visit);
    if (!lookup.exec() || !lookup.next()) return {};
    const auto path=lookup.value(0).toString();
    const auto png=lookup.value(1).toByteArray();
    lookup.finish();
    if (!png.isEmpty()) return QImage::fromData(png,"PNG");
    if (!QFileInfo(path).isFile()) return {};
    QImage image;
    if (Playlist::videoTypes().contains(QFileInfo(path).suffix().toLower())) {
        image=videoFrame(path);
    } else {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const auto raw=reader.size();
        if (raw.width()>previewEdge || raw.height()>previewEdge)
            reader.setScaledSize(raw.scaled(previewEdge,previewEdge,Qt::KeepAspectRatio).expandedTo({1,1}));
        image=reader.read();
    }
    if (image.isNull()) return {};
    if (image.width()>previewEdge || image.height()>previewEdge)
        image=image.scaled(previewEdge,previewEdge,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    QBuffer encoded;
    encoded.open(QIODevice::WriteOnly);
    if (image.save(&encoded,"PNG")) {
        QSqlQuery save(db);
        // A window can remove or replace this visit while its thumbnail is decoding.
        save.prepare("INSERT OR IGNORE INTO history_thumbnails(visit,png) SELECT visit,? FROM history WHERE visit=?");
        save.addBindValue(encoded.data());
        save.addBindValue(visit);
        save.exec();
    }
    return image;
}
}

HistoryThumbnail::HistoryThumbnail(QString databasePath)
    : QQuickImageProvider(Image,ForceAsynchronousImageLoading),m_databasePath(std::move(databasePath)) {}

QImage HistoryThumbnail::requestImage(const QString &id,QSize *size,const QSize &) {
    // Qt Quick loads the visible delegates on its image thread. Qt SQL requires
    // creating and closing the connection on that same thread.
    const auto connection=QUuid::createUuid().toString();
    QImage preview;
    {
        auto db=QSqlDatabase::addDatabase("QSQLITE",connection);
        db.setDatabaseName(m_databasePath);
        db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=3000");
        if (db.open()) preview=readThumbnail(db,id.toLongLong());
    }
    QSqlDatabase::removeDatabase(connection);
    if (size) *size=preview.size();
    return preview;
}
