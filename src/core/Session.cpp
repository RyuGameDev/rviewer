#include "Session.h"
#include "renderer/MpvSurface.h"
#include "renderer/HistoryThumbnail.h"
#include <QQmlEngine>
#include <QApplication>
#include <QPalette>
#include <QStandardPaths>
#include <QIcon>
#include <QImageReader>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSurfaceFormat>
#ifdef Q_OS_WIN
#include <windows.h>
#include <shobjidl.h>
#include <wrl/wrappers/corewrappers.h>
#endif

void configureGraphics() {
#ifdef Q_OS_WIN
    // Keep WinRT alive until Qt has released its cached factories, even after mpv audio stops.
    static Microsoft::WRL::Wrappers::RoInitializeWrapper runtime(RO_INIT_SINGLETHREADED);
#endif
    QCoreApplication::setOrganizationName("RViewer");
    QCoreApplication::setApplicationName("RViewer");
    QCoreApplication::setApplicationVersion("1.3.0");
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    QQuickWindow::setDefaultAlphaBuffer(true);
    QSurfaceFormat fmt=QSurfaceFormat::defaultFormat();
    fmt.setAlphaBufferSize(8);
    QSurfaceFormat::setDefaultFormat(fmt);
}
void configureApplication() {
    QQuickStyle::setStyle("Basic");
    auto *app=qobject_cast<QApplication *>(QCoreApplication::instance());
    app->setWindowIcon(QIcon(":/assets/mark.svg"));
    QPalette palette;
    palette.setColor(QPalette::Window,QColor("#202224")); palette.setColor(QPalette::WindowText,QColor("#eeedeb"));
    palette.setColor(QPalette::Base,QColor("#191b1d")); palette.setColor(QPalette::Text,QColor("#eeedeb"));
    palette.setColor(QPalette::Button,QColor("#383b3d")); palette.setColor(QPalette::ButtonText,QColor("#eeedeb"));
    palette.setColor(QPalette::Highlight,QColor("#b69366")); palette.setColor(QPalette::HighlightedText,Qt::black);
    palette.setColor(QPalette::PlaceholderText,QColor("#b7b6b3"));
    app->setPalette(palette);
    QImageReader::setAllocationLimit(192);
    qmlRegisterType<ImageSurface>("RViewer.Native",1,0,"ImageSurface");
    qmlRegisterType<MpvSurface>("RViewer.Native",1,0,"MpvSurface");
#ifdef Q_OS_WIN
    SetCurrentProcessExplicitAppUserModelID(L"RViewer.Viewer");
#endif
}
Session::Session(const QString &historyDirectory) : player(settings),window(std::make_unique<ViewerWindow>(settings)),
    history(historyDirectory.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) : historyDirectory),
    media(settings,playlist,images,player,*window,history) {
    window->engine()->addImageProvider("history",new HistoryThumbnail(history.databasePath()));
    auto *ctx=window->rootContext();
    ctx->setContextProperty("historyStore",&history);
    ctx->setContextProperty("viewer",window.get());
    ctx->setContextProperty("media",&media);
    ctx->setContextProperty("prefs",&settings);
    ctx->setContextProperty("playlist",&playlist);
    ctx->setContextProperty("images",&images);
    ctx->setContextProperty("player",&player);
}
bool Session::show() {
    window->setTitle("RViewer");
    window->prepare();
    window->setSource(QUrl("qrc:/qml/Main.qml"));
    if (window->status()!=QQuickView::Ready) return false;
    window->show();
    return true;
}
Session::~Session() {
    media.finishHistory();
    window->savePosition(); player.savePosition();
    // Destroy the render thread and its GL context while the client and all QML bindings still exist.
    window.reset();
}
