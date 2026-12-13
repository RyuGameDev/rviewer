#include "MediaController.h"
#include "Playlist.h"
#include "Settings.h"
#include "renderer/ImageLoader.h"
#include "renderer/MpvController.h"
#include "window/ViewerWindow.h"
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFileInfo>
#include <QProcess>
#ifdef Q_OS_WIN
#include <windows.h>
#include <shlobj.h>
#endif

MediaController::MediaController(Settings &s,Playlist &p,ImageLoader &i,MpvController &v,ViewerWindow &w,History &history)
    : m_settings(s),m_playlist(p),m_images(i),m_player(v),m_window(w),m_history(history) {
    connect(&w,&QWindow::xChanged,this,&MediaController::captureView);
    connect(&w,&QWindow::yChanged,this,&MediaController::captureView);
    connect(&w,&QWindow::widthChanged,this,&MediaController::captureView);
    connect(&w,&QWindow::heightChanged,this,&MediaController::captureView);
    connect(&history,&History::storageError,this,&MediaController::notice);
    connect(&w,&ViewerWindow::closed,this,&MediaController::finishHistory);
    connect(&p,&Playlist::selected,this,&MediaController::select);
    connect(&i,&ImageLoader::opened,this,[this](QSize size){if (m_kind=="image") dimensions(size);});
    connect(&v,&MpvController::videoSize,this,[this](QSize size){if (m_kind=="video") dimensions(size);});
    connect(&i,&ImageLoader::failed,this,&MediaController::fail);
    connect(&v,&MpvController::failed,this,&MediaController::fail);
    connect(&v,&MpvController::notice,this,&MediaController::notice);
    const auto scale=[this]{
        m_player.scaling(m_window.full() ? m_settings.value("fullscreenScaling").toString() :
            (m_settings.value("lockAspect").toBool() ? "fit" : m_settings.value("scaling").toString()));
    };
    connect(&w,&ViewerWindow::fullChanged,this,scale);
    connect(&s,&Settings::updated,this,[scale](const QString &key){
        if (key=="scaling" || key=="fullscreenScaling" || key=="lockAspect") scale();
    });
    scale();
}
QString MediaController::name() const { return QFileInfo(m_path).fileName(); }
void MediaController::select(const QString &path) {
    m_restoreFromHistory=false;
    m_player.stop(); m_images.clear(); m_window.setMediaSize({});
    m_path=path; m_pixels={}; m_angle=0; m_error.clear(); m_busy=true;
    const QFileInfo f(path);
    m_window.setTitle(f.fileName()+" — RViewer");
    if (!f.isFile() || !f.isReadable()) { fail("The file is missing or cannot be read."); return; }
    const auto ext=f.suffix().toLower();
    if (Playlist::imageTypes().contains(ext)) { m_kind="image"; emit changed(); m_images.open(path); }
    else if (Playlist::videoTypes().contains(ext)) { m_kind="video"; emit changed(); m_player.open(path); }
    else fail("This file type is not supported by this installation.");
}
void MediaController::fail(const QString &message) {
    m_kind="error"; m_busy=false; m_error=message; m_player.stop(); m_images.clear();
    if (!m_window.full()) m_window.setMediaSize(QSize(392,236)*m_window.devicePixelRatio());
    emit changed();
}
void MediaController::dimensions(QSize size) {
    if (m_closed) return;
    const bool first=m_busy;
    // Keep the previous successful view until the next file actually decodes.
    if (first) {
        m_lastPath=m_path;
        m_lastView=m_history.view(m_path);
        if (m_restoreFromHistory) m_angle=m_lastView.angle;
    }
    m_pixels=size;
    if (m_angle%180) size.transpose();
    m_window.setMediaSize(size);
    if (first && m_restoreFromHistory) m_window.restoreHistoryBounds(m_lastView.bounds);
    m_busy=false;
    captureView();
    emit changed();
}
void MediaController::rotate(int turns) {
    if ((m_kind!="image" && m_kind!="video") || m_pixels.isEmpty()) return;
    m_angle=turns==0 ? 0 : (m_angle+turns*90+360)%360;
    dimensions(m_pixels);
}
void MediaController::captureView() {
    if (m_closed || m_busy || m_lastPath.isEmpty() || m_kind=="error") return;
    const auto bounds=m_window.historyBounds();
    if (!bounds.isEmpty()) m_lastView.bounds=bounds;
    m_lastView.angle=m_angle;
}
void MediaController::finishHistory() {
    if (m_closed) return;
    captureView();
    m_closed=true;
    if (!m_lastPath.isEmpty()) m_history.record(m_lastPath,m_lastView);
}
bool MediaController::openFromHistory(const QString &path) {
    if (!QFileInfo(path).isFile()) {
        emit notice("File is missing: " + path);
        return false;
    }
    m_playlist.open({path});
    // The decoder supplies the dimensions asynchronously after playlist selection.
    m_restoreFromHistory=true;
    return true;
}
void MediaController::openAllHistory(const QString &day) {
    const auto entries=m_history.entries(day);
    QStringList files;
    int skipped=0;
    for (const auto &entry : entries) {
        const auto path=entry.toMap().value("path").toString();
        if (QFileInfo(path).isFile()) files.append(path);
        else ++skipped;
    }
    if (!files.isEmpty()) {
        const auto first=files.takeFirst();
        for (const auto &path : files)
            if (!QProcess::startDetached(QCoreApplication::applicationFilePath(),{"--from-history",path})) ++skipped;
        openFromHistory(first);
    }
    if (skipped) emit notice(QString("Could not open %1 history item(s).").arg(skipped));
}
void MediaController::drop(const QList<QUrl> &urls) {
    QStringList files;
    for (const auto &url:urls) if (url.isLocalFile()) files.append(url.toLocalFile());
    if (files.size()==1 && m_kind=="video" && QStringList{"srt","ass"}.contains(QFileInfo(files.first()).suffix().toLower()))
        m_player.addSubtitle(files.first());
    else if (!files.isEmpty()) m_playlist.open(files);
    else emit notice("Choose a local media file.");
}
QStringList MediaController::choose(const QString &title,const QString &filter,bool multiple) {
    QFileDialog dialog(nullptr,title,m_path.isEmpty()?QString{}:QFileInfo(m_path).absolutePath(),filter);
    dialog.setFileMode(multiple?QFileDialog::ExistingFiles:QFileDialog::ExistingFile);
    dialog.setWindowModality(Qt::WindowModal);
    dialog.winId(); dialog.windowHandle()->setTransientParent(&m_window);
    return dialog.exec()==QDialog::Accepted ? dialog.selectedFiles() : QStringList{};
}
void MediaController::openFiles() {
    const auto filter="Media (*."+Playlist::extensions().join(" *.")+");;All files (*)";
    m_playlist.open(choose("Open media",filter,true));
}
void MediaController::openSubtitle() {
    const auto files=choose("Open subtitles","Subtitles (*.srt *.ass)",false);
    if (!files.isEmpty()) m_player.addSubtitle(files.first());
}
void MediaController::copyPath() { if (!m_path.isEmpty()) QApplication::clipboard()->setText(QDir::toNativeSeparators(m_path)); }
void MediaController::openLocation() {
    if (m_path.isEmpty()) return;
#ifdef Q_OS_WIN
    PIDLIST_ABSOLUTE id=nullptr;
    const auto path=QDir::toNativeSeparators(m_path).toStdWString();
    if (SUCCEEDED(SHParseDisplayName(path.c_str(),nullptr,&id,0,nullptr))) {
        const HRESULT hr=SHOpenFolderAndSelectItems(id,0,nullptr,0); CoTaskMemFree(id);
        if (SUCCEEDED(hr)) return;
    }
#endif
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_path).absolutePath()));
}
void MediaController::defaultApps() {
#ifdef Q_OS_WIN
    if (!QDesktopServices::openUrl(QUrl("ms-settings:defaultapps"))) emit notice("Open Apps → Default apps in Windows Settings.");
#else
    emit notice("File associations are managed in Windows Settings.");
#endif
}
