#include "Playlist.h"
#include <QCollator>
#include <QDirIterator>
#include <QImageReader>
#include <QPromise>
#include <QtConcurrentRun>

QStringList Playlist::imageTypes() {
    static const auto list = [] {
        const auto supported = QImageReader::supportedImageFormats();
        QStringList result;
        for (const QByteArray ext : {"jpg","jpeg","png","webp","gif","bmp","tif","tiff","ico","svg"})
            if (supported.contains(ext)) result.append(QString::fromLatin1(ext));
        return result;
    }();
    return list;
}
QStringList Playlist::videoTypes() {
    return {"mp4","mkv","mov","avi","webm","m4v","mpeg","mpg","flv","wmv","ts","m2ts","3gp"};
}
QStringList Playlist::extensions() { return imageTypes() + videoTypes(); }
Playlist::~Playlist() { if (m_scan) m_scan->cancel(); }

void Playlist::open(QStringList paths) {
    if (paths.isEmpty()) return;
    if (m_scan) { m_scan->cancel(); m_scan = nullptr; }
    m_files.clear();
    QSet<QString> seen;
    for (const QString &path : paths) {
        if (path.isEmpty()) continue;
        const QString absolute = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
#ifdef Q_OS_WIN
        const auto key = absolute.toCaseFolded();
#else
        const auto &key = absolute;
#endif
        if (!seen.contains(key)) { seen.insert(key); m_files.append(absolute); }
    }
    if (m_files.isEmpty()) return;
    m_index = 0; emit changed(); emit selected(current());
    if (m_files.size() != 1) return;
    const auto file = current();
    const auto types = extensions();
    auto *job = new QFutureWatcher<QStringList>(this);
    m_scan = job;
    connect(job, &QFutureWatcherBase::finished, this, [this,job,file] {
        job->deleteLater();
        if (m_scan != job || job->isCanceled()) return;
        m_scan = nullptr;
        const auto files = job->result();
#ifdef Q_OS_WIN
        const auto it = std::find_if(files.cbegin(), files.cend(), [&](const QString &p){return p.compare(file,Qt::CaseInsensitive)==0;});
        const int index = it == files.cend() ? -1 : int(it - files.cbegin());
#else
        const int index = int(files.indexOf(file));
#endif
        if (index >= 0) { m_files = files; m_index = index; emit changed(); }
    });
    job->setFuture(QtConcurrent::run([folder=QFileInfo(file).absolutePath(),types](QPromise<QStringList> &promise) {
        struct Entry { QString path; QCollatorSortKey sortKey; };
        QCollator collator{QLocale{QLocale::English}};
        collator.setNumericMode(true); collator.setCaseSensitivity(Qt::CaseInsensitive);
        QList<Entry> entries;
        QDirIterator it(folder,QDir::Files | QDir::Readable | QDir::NoDotAndDotDot);
        while (it.hasNext() && !promise.isCanceled()) {
            const auto info=it.nextFileInfo();
            if (types.contains(info.suffix().toLower())) entries.append({info.absoluteFilePath(),collator.sortKey(info.fileName())});
        }
        if (promise.isCanceled()) return;
        std::sort(entries.begin(),entries.end(),[](const Entry &a,const Entry &b) {
            const int cmp=a.sortKey.compare(b.sortKey);
            return cmp ? cmp<0 : a.path<b.path;
        });
        QStringList result; result.reserve(entries.size());
        for (const auto &entry : entries) result.append(entry.path);
        promise.addResult(result);
    }));
}
void Playlist::step(int direction) {
    if (count() < 2) return;
    m_index = (m_index + (direction < 0 ? -1 : 1) + count()) % count();
    emit changed(); emit selected(current());
}
