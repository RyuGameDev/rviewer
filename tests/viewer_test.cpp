#include "core/Session.h"
#include "renderer/HistoryThumbnail.h"
#include <QSqlQuery>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QNativeGestureEvent>
#include <QPointingDevice>
#include <QQuickItem>
#include <QScreen>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <clocale>
#include <cmath>
#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#endif

namespace {
QString sample(const char *name) { return QDir(QStringLiteral(RV_MEDIA_DIR)).filePath(QString::fromUtf8(name)); }
QImage displayed(Session &s) {
    // Sample the viewer's rendered scene even if a tooltip or another window covers it.
    return s.window->grabWindow();
}
bool ready(Session &s, const QString &kind) {
    const bool finished = QTest::qWaitFor([&]{return s.media.kind()=="error" ||
        (s.media.kind()==kind && !s.media.busy() && (kind!="video" || s.player.loaded()));},10000);
    if (s.media.kind()=="error") qWarning().noquote()<<s.media.error();
    return finished && s.media.kind()==kind && !s.media.busy() && (kind!="video" || s.player.loaded());
}
QSqlDatabase historyDatabase(const History &history) {
    for (const auto &name : QSqlDatabase::connectionNames()) {
        if (!QSqlDatabase::contains(name)) continue;
        const auto db=QSqlDatabase::database(name);
        if (db.databaseName()==history.databasePath()) return db;
    }
    return {};
}
QQuickItem *visibleItem(QQuickItem *root, const QString &name) {
    if (!root->isVisible()) return nullptr;
    if (root->objectName()==name) return root;
    for (auto *child : root->childItems())
        if (auto *match=visibleItem(child,name)) return match;
    return nullptr;
}
}
class ViewerTests : public QObject {
    Q_OBJECT
private:
    QTemporaryDir temp;
    std::unique_ptr<Session> s;
    const QPoint originalCursor=QCursor::pos();
    void parkCursor() {
        // Avoid hovering a video control or a compact History button while sampling pixels.
        QCursor::setPos(s->window->screen()->availableGeometry().topLeft()+QPoint(12,12));
    }
private slots:
    void initTestCase() {
        QVERIFY(temp.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,temp.path());
        s=std::make_unique<Session>(temp.path());
        s->settings.set("hwdec","no"); s->settings.set("autoplay",false);
        QVERIFY(s->show()); QVERIFY(QTest::qWaitForWindowExposed(s->window.get()));
        parkCursor();
        s->window->requestActivate();
        QVERIFY(s->window->flags().testFlag(Qt::FramelessWindowHint));
    }
    void homeHistoryButton() {
        auto *win=s->window.get();
        auto *button=win->rootObject()->findChild<QQuickItem *>("homeHistory");
        QVERIFY(button && button->isVisible());
        const QRectF bounds=button->mapRectToScene(button->boundingRect());
        // Look for light lettering in the right half, excluding the icon and outline.
        const auto hasText=[&] {
            const QImage screen=displayed(*s);
            if (screen.isNull()) return false;
            const qreal scale=double(screen.width())/win->width();
            const QRect label(qRound(bounds.center().x()*scale),qRound((bounds.top()+6)*scale),
                              qRound((bounds.width()/2-8)*scale),qRound((bounds.height()-12)*scale));
            const auto pixels=screen.copy(label);
            int light=0;
            for (int y=0;y<pixels.height();++y)
                for (int x=0;x<pixels.width();++x)
                    if (qGray(pixels.pixel(x,y))>180) ++light;
            return light>=8;
        };
        QTRY_VERIFY(hasText());
        QTest::mouseClick(win,Qt::LeftButton,Qt::NoModifier,bounds.center().toPoint());
        QWindow *dialog=nullptr;
        for (auto *window : QGuiApplication::topLevelWindows())
            if (window->title()=="Viewing history") dialog=window;
        QVERIFY(dialog);
        QTRY_VERIFY(dialog->isVisible());
        dialog->close();
        win->requestActivate();
    }
    void images_data() {
        QTest::addColumn<QString>("file"); QTest::addColumn<QSize>("size");
        for (auto ext:{"jpg","bmp","tiff","webp"}) QTest::newRow(ext)<<("bands."+QString(ext))<<QSize(160,90);
        QTest::newRow("PNG alpha")<<QString("portrait.png")<<QSize(90,160);
        QTest::newRow("JPEG EXIF 6")<<QString("oriented.jpeg")<<QSize(90,160);
        QTest::newRow("SVG")<<QString("shape.svg")<<QSize(120,80);
        QTest::newRow("ICO")<<QString("image.ico")<<QSize(64,64);
        QTest::newRow("large JPEG")<<QString("large.jpg")<<QSize(15000,400);
    }
    void images() {
        QFETCH(QString,file); QFETCH(QSize,size);
        s->playlist.open({sample(qPrintable(file))}); QVERIFY(ready(*s,"image"));
        QCOMPARE(s->media.pixels(),size); QVERIFY(!s->images.frame().isNull());
        QVERIFY(s->images.frame().width()<=4096);
        if (file=="portrait.png") {
            QCOMPARE(s->images.frame().pixelColor(85,85).alpha(),0);
            QTRY_VERIFY(([&]{ const auto screen=displayed(*s);
                return !screen.isNull() && screen.pixelColor(screen.width()/4,screen.height()/2).green()>90;
            })());
        }
    }
    void animatedGif() {
        s->playlist.open({sample("animated.gif")}); QVERIFY(ready(*s,"image"));
        const auto first=s->images.frame().pixelColor(0,0);
        QTRY_VERIFY_WITH_TIMEOUT(s->images.frame().pixelColor(0,0)!=first,1500);
    }
    void photoPinchZoom() {
        s->playlist.open({sample("bands.jpg")}); QVERIFY(ready(*s,"image"));
        auto *image=s->window->rootObject()->findChild<QQuickItem *>("imageSurface"); QVERIFY(image);
        const QRect geometry=s->window->geometry();
        const QPointF anchor(geometry.width()*.25,geometry.height()*.25);
        const QPointF originalPoint=image->mapFromScene(anchor);
        const auto wheel=[&](int delta,Qt::KeyboardModifiers modifiers=Qt::ControlModifier) {
            QWheelEvent event(anchor,s->window->mapToGlobal(anchor),{},{0,delta},Qt::NoButton,
                              modifiers,Qt::NoScrollPhase,false);
            QCoreApplication::sendEvent(s->window.get(),&event);
        };
        const auto bandColor=[&]{
            const auto frame=displayed(*s);
            return frame.isNull() ? QColor() : frame.pixelColor(frame.width()/4,frame.height()*5/8);
        };
        QTRY_VERIFY(bandColor().blue()>150);
        wheel(480); QTRY_COMPARE(image->scale(),2.);
        QVERIFY(QLineF(originalPoint,image->mapFromScene(anchor)).length()<1.1);
        QCOMPARE(s->window->geometry(),geometry);
        QTRY_VERIFY(bandColor().red()>150);
        wheel(-960); QTRY_COMPARE(image->scale(),.5);
        wheel(9600); QTRY_COMPARE(image->scale(),16.);
        wheel(-9600); QTRY_COMPARE(image->scale(),.25);
        QTest::keyClick(s->window.get(),Qt::Key_0,Qt::ControlModifier); QTRY_COMPARE(image->scale(),1.);
        wheel(120,Qt::NoModifier); QTRY_VERIFY(s->window->width()>geometry.width()); QCOMPARE(image->scale(),1.);
        s->window->fit(); s->window->toggleFullscreen(); QTRY_VERIFY(s->window->full());
        const QRect fullGeometry=s->window->geometry();
        const QPointF center(s->window->width()/2.,s->window->height()/2.);
        QPointingDevice pad("Test touchpad",717,QInputDevice::DeviceType::TouchPad,
                            QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position,2,0);
        const auto gesture=[&](Qt::NativeGestureType type,qreal delta) {
            QNativeGestureEvent event(type,&pad,2,center,center,s->window->mapToGlobal(center),delta,{});
            QCoreApplication::sendEvent(s->window.get(),&event);
        };
        gesture(Qt::BeginNativeGesture,0); gesture(Qt::ZoomNativeGesture,.5); gesture(Qt::EndNativeGesture,0);
        QTRY_COMPARE(image->scale(),1.5); QCOMPARE(s->window->geometry(),fullGeometry);
        s->playlist.open({sample("animated.gif")}); QVERIFY(ready(*s,"image")); QCOMPARE(image->scale(),1.);
        s->playlist.open({sample("avc.mp4")}); QVERIFY(ready(*s,"video"));
        gesture(Qt::BeginNativeGesture,0); gesture(Qt::ZoomNativeGesture,.5); gesture(Qt::EndNativeGesture,0);
        QCOMPARE(image->scale(),1.);
        s->window->toggleFullscreen(); QTRY_VERIFY(!s->window->full());
    }
#ifdef Q_OS_WIN
    void touchpadWheelMessage() {
        s->playlist.open({sample("bands.jpg")}); QVERIFY(ready(*s,"image"));
        auto *image=s->window->rootObject()->findChild<QQuickItem *>("imageSurface"); QVERIFY(image);
        const QRect before=s->window->geometry();
        HWND hwnd=reinterpret_cast<HWND>(s->window->winId());
        POINT anchor{40,23}; QVERIFY(ClientToScreen(hwnd,&anchor));
        const LPARAM position=MAKELPARAM(anchor.x,anchor.y);
        for (int i=0;i<4;++i) SendMessageW(hwnd,WM_MOUSEWHEEL,MAKEWPARAM(MK_CONTROL,30),position);
        QTRY_VERIFY(std::abs(image->scale()-std::exp2(.25))<.0001);
        SendMessageW(hwnd,WM_MOUSEWHEEL,MAKEWPARAM(MK_CONTROL,-120),position);
        QTRY_VERIFY(std::abs(image->scale()-1.)<.0001);
        QCOMPARE(s->window->geometry(),before);
    }
#endif
    void navigationRotationAndFullscreen() {
        QDir d(temp.filePath("gambar ü 日本")); QVERIFY(d.mkpath("."));
        for (const char *name:{"image1.jpg","image2.jpg","image10.jpg"})
            QVERIFY(QFile::copy(sample("bands.jpg"),d.filePath(name)));
        s->playlist.open({d.filePath("image2.jpg")}); QVERIFY(ready(*s,"image"));
        QTRY_COMPARE(s->playlist.count(),3); QCOMPARE(s->playlist.index(),1);
        s->playlist.step(1); QCOMPARE(s->media.name(),QString("image10.jpg")); QVERIFY(ready(*s,"image"));
        const QRect before=s->window->geometry();
        QTest::keyClick(s->window.get(),Qt::Key_Right,Qt::AltModifier);
        QTRY_COMPARE(s->media.angle(),90);
        QCOMPARE(s->window->size(),before.size().transposed());
        QVERIFY((s->window->geometry().center()-before.center()).manhattanLength()<=2);
        QTest::keyClick(s->window.get(),Qt::Key_Up,Qt::AltModifier); QTRY_COMPARE(s->media.angle(),0);
        const QRect restore=s->window->geometry();
        s->window->toggleFullscreen(); QTRY_VERIFY(s->window->full());
        s->window->toggleFullscreen(); QTRY_COMPARE(s->window->geometry(),restore);
        s->window->wheel(1); QVERIFY(s->window->width()>before.width());
        s->window->fit(); QCOMPARE(s->window->size(),before.size());
        s->media.drop({QUrl::fromLocalFile(d.filePath("image1.jpg")),QUrl::fromLocalFile(sample("avc.mp4"))});
        QCOMPARE(s->playlist.count(),2); s->playlist.step(1); QVERIFY(ready(*s,"video"));
    }
    void resizedWindowNavigation() {
        auto *win=s->window.get();
        const QString landscape=temp.filePath("landscape.png");
        QImage photo(960,540,QImage::Format_RGB32);
        photo.fill(Qt::darkCyan); QVERIFY(photo.save(landscape));
        s->playlist.open({landscape,sample("portrait.png"),sample("main10.mkv"),sample("large.jpg"),sample("image.ico")});
        QVERIFY(ready(*s,"image")); win->fit();
        const QSize initial=win->size();
        win->wheel(-8);
        const QSize manual=win->size();
        QVERIFY(manual.width()<initial.width());
        const auto sizeMatches=[](QSize size,QSize expected) {
            return std::abs(size.width()-expected.width())<=1 && std::abs(size.height()-expected.height())<=1;
        };
        const auto next=[&] { QTest::keyClick(win,Qt::Key_PageDown); };
        next(); QVERIFY(ready(*s,"image")); QCOMPARE(s->media.name(),QString("portrait.png"));
        QTRY_VERIFY(sizeMatches(win->size(),manual.transposed()));
        auto *picture=win->rootObject()->findChild<QQuickItem *>("imageSurface"); QVERIFY(picture);
        QTRY_VERIFY(sizeMatches(picture->size().toSize(),win->size()));
        QTest::keyClick(win,Qt::Key_F11); QTRY_VERIFY(win->full());
        QTest::qWait(50);
        const QRect fullBounds=win->geometry();
        next(); QVERIFY(ready(*s,"video")); QCOMPARE(win->geometry(),fullBounds); QVERIFY(win->full());
        next(); QVERIFY(ready(*s,"image")); QCOMPARE(win->geometry(),fullBounds); QVERIFY(win->full());
        QTest::keyClick(win,Qt::Key_PageUp); QVERIFY(ready(*s,"video")); QCOMPARE(win->geometry(),fullBounds);
        QTest::keyClick(win,Qt::Key_F11); QTRY_VERIFY(!win->full()); QTRY_VERIFY(sizeMatches(win->size(),manual));
        next(); QVERIFY(ready(*s,"image")); QCOMPARE(s->media.name(),QString("large.jpg"));
        QTRY_COMPARE(win->width(),manual.width());
        QVERIFY(std::abs(win->height()-qRound(manual.width()*400./15000))<=1);
        next(); QVERIFY(ready(*s,"image")); QCOMPARE(s->media.name(),QString("image.ico"));
        QTRY_COMPARE(win->width(),win->height());
        QVERIFY(std::abs(win->width()-std::sqrt(double(manual.width())*manual.height()))<=1);
        next(); QVERIFY(ready(*s,"image")); QCOMPARE(s->media.name(),QString("landscape.png"));
        QTRY_VERIFY(sizeMatches(win->size(),manual));
        win->showMinimized(); QTRY_COMPARE(win->visibility(),QWindow::Minimized);
        s->playlist.step(1); QVERIFY(ready(*s,"image"));
        win->showNormal(); QTRY_VERIFY(sizeMatches(win->size(),manual.transposed()));
        s->playlist.step(-1); QVERIFY(ready(*s,"image")); QTRY_VERIFY(sizeMatches(win->size(),manual));
        QTest::keyClick(win,Qt::Key_0,Qt::ControlModifier); QTRY_COMPARE(win->size(),initial);
        next(); QVERIFY(ready(*s,"image"));
        QTRY_COMPARE(win->size(),(QSizeF(90,160)/win->devicePixelRatio()).toSize());
    }
#ifdef Q_OS_WIN
    void rememberNativeDrag() {
        auto *win=s->window.get();
        s->playlist.open({sample("bands.jpg"),sample("portrait.png"),sample("main10.mkv"),sample("large.jpg")});
        QVERIFY(ready(*s,"image")); win->fit();
        const HWND hwnd=reinterpret_cast<HWND>(win->winId());
        const auto drag=[&](QSize physical) {
            RECT bounds{}; QVERIFY(GetWindowRect(hwnd,&bounds));
            SendMessageW(hwnd,WM_ENTERSIZEMOVE,0,0);
            bounds.right=bounds.left+physical.width(); bounds.bottom=bounds.top+physical.height();
            SendMessageW(hwnd,WM_SIZING,WMSZ_BOTTOMRIGHT,reinterpret_cast<LPARAM>(&bounds));
            QVERIFY(SetWindowPos(hwnd,nullptr,0,0,bounds.right-bounds.left,bounds.bottom-bounds.top,
                                 SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE));
            SendMessageW(hwnd,WM_EXITSIZEMOVE,0,0);
        };
        drag({96,54});
        const QSize manual=(QSizeF(96,54)/win->devicePixelRatio()).toSize();
        QTRY_COMPARE(win->size(),manual);
        s->playlist.step(1); QVERIFY(ready(*s,"image")); QTRY_COMPARE(win->size(),manual.transposed());
        s->playlist.step(1); QVERIFY(ready(*s,"video")); QTRY_COMPARE(win->size(),manual);
        s->playlist.step(1); QVERIFY(ready(*s,"image")); QVERIFY(win->height()<manual.height());
        // A move or a cancelled edge drag on the panorama must not replace the reference.
        SendMessageW(hwnd,WM_ENTERSIZEMOVE,0,0);
        win->setPosition(win->position()+QPoint(4,3));
        SendMessageW(hwnd,WM_EXITSIZEMOVE,0,0);
        RECT proposed{}; QVERIFY(GetWindowRect(hwnd,&proposed));
        SendMessageW(hwnd,WM_ENTERSIZEMOVE,0,0); proposed.right+=48;
        SendMessageW(hwnd,WM_SIZING,WMSZ_RIGHT,reinterpret_cast<LPARAM>(&proposed));
        SendMessageW(hwnd,WM_EXITSIZEMOVE,0,0);
        s->playlist.step(1); QVERIFY(ready(*s,"image")); QTRY_COMPARE(win->size(),manual);
        s->settings.set("lockAspect",false);
        drag({190,145});
        const QSize freeSize=(QSizeF(190,145)/win->devicePixelRatio()).toSize();
        QTRY_COMPARE(win->size(),freeSize);
        s->playlist.step(1); QVERIFY(ready(*s,"image")); QTRY_COMPARE(win->size(),freeSize);
        s->playlist.step(1); QVERIFY(ready(*s,"video")); QTRY_COMPARE(win->size(),freeSize);
        s->settings.set("lockAspect",true); win->fit();
    }
#endif
    void longUnicodePath() {
        QString folder=temp.path();
        while (folder.size()<280) folder+="/Unicode 雪 with spaces 0123456789";
        QVERIFY(QDir().mkpath(folder));
        const QString file=folder+"/portrait.png";
        QVERIFY(QFile::copy(sample("portrait.png"),file));
        s->playlist.open({file}); QVERIFY(ready(*s,"image")); QCOMPARE(s->media.pixels(),QSize(90,160));
        const QString clip=folder+"/movie.mkv";
        QVERIFY(QFile::copy(sample("main10.mkv"),clip)); s->playlist.open({clip});
        QVERIFY(ready(*s,"video"));
    }
    void videos_data() {
        QTest::addColumn<QString>("file"); QTest::addColumn<QSize>("size");
        for (const char *name:{"avc.mp4","hevc.mp4","main10.mkv","vp8.webm","vp9.webm","av1.mkv","part2.avi",
                 "mpeg2.mpg","program.mpeg","flash.flv","windows.wmv","transport.ts","transport.m2ts","quicktime.mov","mobile.3gp","movie.m4v"})
            QTest::newRow(name)<<QString(name)<<QSize(160,90);
        QTest::newRow("rotation metadata")<<QString("rotated.mov")<<QSize(90,160);
        QTest::newRow("sample aspect 2:1")<<QString("anamorphic.mp4")<<QSize(320,90);
    }
    void videos() {
        QFETCH(QString,file); QFETCH(QSize,size);
        s->playlist.open({sample(qPrintable(file))}); QVERIFY2(ready(*s,"video"),qPrintable(file));
        QCOMPARE(s->media.pixels(),size);
        auto *surface=s->window->rootObject()->findChild<QQuickItem *>("videoSurface");
        QVERIFY(surface); QCOMPARE(surface->size(),s->window->rootObject()->size());
        if (file!="rotated.mov") {
            // Sample above the bottom overlay, inside the red upper half. Both a black FBO and inverted output fail.
            QColor pixel;
            bool rendered=QTest::qWaitFor([&] {
                auto frame=displayed(*s); if (frame.isNull()) return false;
                pixel=frame.pixelColor(frame.width()/8,std::max(1,frame.height()/16));
                return pixel.red()>140 && pixel.blue()<100;
            },3000);
            QVERIFY2(rendered,qPrintable(QString("Upper-band pixel %1 at %2x%3").arg(pixel.name()).arg(s->window->width()).arg(s->window->height())));
        }
        QVERIFY(s->player.decoder().isEmpty() || s->player.decoder()=="no");
    }
    void transport() {
        s->playlist.open({sample("avc.mp4"),sample("portrait.png")}); QVERIFY(ready(*s,"video"));
        s->settings.set("hideDelay",400);
        const auto geom=s->window->geometry();
        auto *overlay=s->window->rootObject()->findChild<QQuickItem *>("videoControls");
        auto *strip=s->window->rootObject()->findChild<QQuickItem *>("transport");
        QVERIFY(overlay && strip); QTRY_VERIFY(s->player.paused());
        s->player.seek(5,false); QTRY_VERIFY(std::abs(s->player.position()-5)<.3);
        QTest::keyClick(s->window.get(),Qt::Key_Right); QVERIFY(ready(*s,"image"));
        QTest::keyClick(s->window.get(),Qt::Key_Left); QVERIFY(ready(*s,"video"));
        s->player.setVolume(33); QTRY_COMPARE(s->player.volume(),33.);
        s->player.toggleMute(); QTRY_VERIFY(s->player.muted()); s->player.toggleMute();
        s->player.setSpeed(1.5); QTRY_COMPARE(s->player.speed(),1.5);
        QCursor::setPos(s->window->mapToGlobal(QPoint(1,1)));
        QTest::mouseMove(s->window.get(),QPoint(1,1));
        QTest::keyClick(s->window.get(),Qt::Key_Space); QTRY_VERIFY(!s->player.paused());
        const bool hidden=QTest::qWaitFor([&]{return !strip->isEnabled();},3000);
        QVERIFY2(hidden,qPrintable(QString("awake=%1 held=%2 hovered=%3 paused=%4")
            .arg(overlay->property("awake").toBool()).arg(overlay->property("held").toBool())
            .arg(overlay->property("overControl").toBool()).arg(s->player.paused())));
        QTRY_VERIFY(strip->opacity()<.01); QCOMPARE(s->window->geometry(),geom);
        QTest::mouseMove(s->window.get(),QPoint(16,16)); QTRY_VERIFY(strip->isEnabled());
        s->player.togglePause(); QTRY_VERIFY(s->player.paused());
        auto *timeline=s->window->rootObject()->findChild<QQuickItem *>("timeline");
        QVERIFY(timeline && timeline->isEnabled());
        // The slider maps time to the handle's center. Its padding matters on high-DPI screens.
        auto *handle=timeline->property("handle").value<QQuickItem *>();
        QVERIFY(handle);
        const auto start=timeline->property("leftPadding").toReal()+handle->width()/2;
        const auto range=timeline->property("availableWidth").toReal()-handle->width();
        const QPoint position=timeline->mapToScene({start+range*.25,timeline->height()/2}).toPoint();
        QTest::mouseClick(s->window.get(),Qt::LeftButton,Qt::NoModifier,position);
        parkCursor();
        QTRY_VERIFY_WITH_TIMEOUT(std::abs(s->player.position()-12)<2,3000);
        QCOMPARE(s->window->geometry(),geom);
        s->settings.set("rememberPosition",true);
        s->playlist.open({sample("portrait.png")}); QVERIFY(ready(*s,"image"));
        s->playlist.open({sample("avc.mp4")}); QVERIFY(ready(*s,"video"));
        QTRY_VERIFY(std::abs(s->player.position()-12)<2);
        s->settings.set("rememberPosition",false);
    }
    void centeredTransport_data() {
        QTest::addColumn<QString>("file");
        for (auto name: {"avc.mp4","rotated.mov","anamorphic.mp4"})
            QTest::newRow(name) << QString(name);
    }
    void centeredTransport() {
        QFETCH(QString,file);
        s->playlist.open({sample(qPrintable(file)),sample("portrait.png")});
        QVERIFY(ready(*s,"video"));
        auto *window=s->window.get();
        const auto root=window->rootObject();
        auto *play=root->findChild<QQuickItem *>("playPause");
        auto *prev=root->findChild<QQuickItem *>("previousMedia");
        auto *next=root->findChild<QQuickItem *>("nextMedia");
        QVERIFY(play && prev && next);
        const auto wide=QSize(640,360).boundedTo(window->screen()->availableGeometry().size());
        for (QSize size : {wide,QSize(429,240),QSize(188,100),QSize(112,63),QSize(60,32),QSize(500,280)}) {
            window->resize(size);
            QTRY_VERIFY(std::abs(play->mapToScene(play->boundingRect().center()).x()-size.width()/2.)<=1);
            for (auto *button : {prev,play,next}) {
                QVERIFY(button->isVisible());
                const QRectF bounds=button->mapRectToScene(button->boundingRect());
                QVERIFY(QRectF(QPointF(),size).contains(bounds));
            }
        }
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,next->mapToScene(next->boundingRect().center()).toPoint());
        QVERIFY(ready(*s,"image"));
    }
    void videoRotationAndHistory() {
        QVERIFY(s->history.clear());
        const auto clip=sample("avc.mp4"), photo=sample("portrait.png");
        auto *window=s->window.get();
        s->playlist.open({clip,photo}); QVERIFY(ready(*s,"video")); window->fit();
        QTest::keyClick(window,Qt::Key_Right,Qt::AltModifier);
        QTRY_COMPARE(s->media.angle(),90);
        QVERIFY(window->height()>window->width());
        // The top red band moves to the right while the overlay stays horizontal.
        const auto rightBand=[&] {
            const auto image=displayed(*s);
            return image.isNull() ? QColor() : image.pixelColor(image.width()*3/4,image.height()/4);
        };
        QTRY_VERIFY(rightBand().red()>140 && rightBand().blue()<100);
        window->setGeometry(40,70,144,256);
        const QRect saved=window->geometry();
        QTest::keyClick(window,Qt::Key_Right); QVERIFY(ready(*s,"image"));
        History reader(temp.path());
        QVERIFY(reader.entries().isEmpty());
        const auto visit=reader.record(clip,{saved,90});
        QVERIFY(visit);
        QVERIFY(s->media.openFromHistory(clip)); QVERIFY(ready(*s,"video"));
        QCOMPARE(window->geometry(),saved); QCOMPARE(s->media.angle(),90);
        QCOMPARE(reader.view(clip).visit,visit);
        QTest::keyClick(window,Qt::Key_Up,Qt::AltModifier);
        QTRY_COMPARE(s->media.angle(),0);
        QCOMPARE(reader.view(clip).angle,90);
        QVERIFY(reader.remove(clip));
        QVERIFY(s->history.entries().isEmpty());
        s->playlist.open({sample("rotated.mov")}); QVERIFY(ready(*s,"video"));
        window->fit();
        const auto encodedOrientation=window->size();
        QTest::keyClick(window,Qt::Key_Left,Qt::AltModifier);
        QTRY_COMPARE(window->size(),encodedOrientation.transposed());
        QTest::keyClick(window,Qt::Key_Up,Qt::AltModifier);
        QTRY_COMPARE(window->size(),encodedOrientation);
    }
    void historyOnClose() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        History reader(dir.path());
        const auto image=sample("bands.jpg"), photo=sample("portrait.png"), clip=sample("avc.mp4");
        qint64 visit=0;
        {
            Session first(dir.path()), second(dir.path());
            QVERIFY(first.show()); QVERIFY(second.show());
            first.playlist.open({image,clip,photo}); QVERIFY(ready(first,"image"));
            first.playlist.step(1); QVERIFY(ready(first,"video"));
            first.playlist.step(1); QVERIFY(ready(first,"image"));
            first.media.rotate(1);
            first.window->setGeometry(40,70,256,144);
            const auto bounds=first.window->geometry();
            second.playlist.open({clip}); QVERIFY(ready(second,"video"));
            QVERIFY(reader.entries().isEmpty());
            // A failed selection must not replace the last successfully displayed item.
            first.playlist.open({dir.filePath("missing.png")});
            QCOMPARE(first.media.kind(),QString("error"));
            QVERIFY(first.window->close());
            QCOMPARE(reader.entries().size(),1);
            const auto saved=reader.view(photo);
            QCOMPARE(saved.bounds,bounds); QCOMPARE(saved.angle,90);
            visit=saved.visit;
            QVERIFY(visit);
            // Leave the second window open to exercise the shutdown fallback.
        }
        QCOMPARE(reader.entries().size(),2);
        QCOMPARE(reader.view(photo).visit,visit);
        QVERIFY(reader.view(clip).visit);
        QVERIFY(!reader.view(image).visit);
        {
            Session reopened(dir.path());
            QVERIFY(reopened.show());
            QVERIFY(reopened.media.openFromHistory(photo)); QVERIFY(ready(reopened,"image"));
            QCOMPARE(reopened.media.angle(),90);
            QVERIFY(reader.remove(photo));
            QVERIFY(reopened.window->close());
        }
        QCOMPARE(reader.entries().size(),1);
        QCOMPARE(reader.entries().first().toMap()["path"].toString(),clip);
        s->window->requestActivate();
    }
    void historyDayActions() {
        History history(temp.path());
        QVERIFY(history.clear());
        const QDate date(2026,11,1);
        const auto day=date.toString(Qt::ISODate);
        const auto start=date.startOfDay().toMSecsSinceEpoch();
        const auto end=date.addDays(1).startOfDay().toMSecsSinceEpoch();
        const auto image=sample("bands.jpg"), photo=sample("portrait.png"), after=sample("shape.svg");
        const auto db=historyDatabase(history);
        QVERIFY(db.isOpen());
        const auto seed=[&](const QString &path,qint64 time) {
            QSqlQuery q(db);
            q.prepare("UPDATE history SET viewed=? WHERE visit=?");
            q.addBindValue(time);
            q.addBindValue(history.record(path,{}));
            return q.exec() && q.numRowsAffected()==1;
        };
        QVERIFY(seed(temp.filePath("missing.png"),start-1));
        QVERIFY(seed(image,start));
        QVERIFY(seed(photo,end-1));
        QVERIFY(seed(after,end));
        QVERIFY(!history.clearDay(""));
        QVERIFY(!history.clearDay("invalid"));
        QCOMPARE(history.entries().size(),4);
        const auto entries=history.entries(day);
        QCOMPARE(entries.size(),2);
        QCOMPARE(entries.first().toMap()["path"].toString(),photo);
        QCOMPARE(entries.last().toMap()["path"].toString(),image);
        QCOMPARE(entries.last().toMap()["day"].toString(),day);
        QVERIFY(!history.dayLabel(day).isEmpty());

        QQuickWindow *panel=nullptr;
        for (auto *window : QGuiApplication::topLevelWindows())
            if (window->title()=="Viewing history" && window->transientParent()==s->window.get())
                panel=qobject_cast<QQuickWindow *>(window);
        QVERIFY(panel);
        QVERIFY(QMetaObject::invokeMethod(panel,"present"));
        QVERIFY(QTest::qWaitForWindowExposed(panel));
        const auto click=[&](const QString &name) {
            QQuickItem *item=nullptr;
            QTRY_VERIFY((item=visibleItem(panel->contentItem(),name)));
            QTest::mouseClick(panel,Qt::LeftButton,Qt::NoModifier,
                              item->mapToScene(item->boundingRect().center()).toPoint());
        };
        auto *confirm=panel->findChild<QObject *>("confirmClear");
        QVERIFY(confirm);
        click("deleteDay-"+day);
        QTRY_VERIFY(confirm->property("visible").toBool());
        QCOMPARE(confirm->property("day").toString(),day);
        click("cancelDelete");
        QTRY_VERIFY(!confirm->property("visible").toBool());
        QCOMPARE(history.entries().size(),4);
        click("deleteDay-"+day);
        QTRY_VERIFY(confirm->property("visible").toBool());
        click("deleteHistory");
        QCOMPARE(history.entries().size(),2);
        QVERIFY(history.entries(day).isEmpty());
        QVERIFY(QFileInfo::exists(image)); QVERIFY(QFileInfo::exists(photo));
        QTRY_VERIFY(!visibleItem(panel->contentItem(),"deleteDay-"+day));
        QSignalSpy notices(&s->media,&MediaController::notice);
        click("openDay-"+date.addDays(1).toString(Qt::ISODate));
        QTRY_VERIFY(!panel->isVisible());
        QVERIFY(ready(*s,"image"));
        QCOMPARE(s->media.path(),after);
        QVERIFY(notices.isEmpty()); // The missing file belongs to another date.
        QVERIFY(history.clear());
        s->window->requestActivate();
    }
    void historyThumbnails() {
        QTemporaryDir directory;
        History history(directory.path());
        HistoryThumbnail provider(history.databasePath());
        const auto image=sample("bands.jpg"), video=sample("avc.mp4");
        const auto photoVisit=history.record(image,{}), videoVisit=history.record(video,{});
        QVERIFY(photoVisit && videoVisit);
        for (const auto visit : {photoVisit,videoVisit}) {
            const auto thumbnail=provider.requestImage(QString::number(visit),nullptr,{});
            QVERIFY(!thumbnail.isNull());
            QVERIFY(thumbnail.width()<=144 && thumbnail.height()<=144);
            QVERIFY(thumbnail.pixelColor(thumbnail.width()/2,thumbnail.height()/4).red()>140);
            QVERIFY(thumbnail.pixelColor(thumbnail.width()/2,thumbnail.height()*3/4).blue()>140);
        }
        const auto count=[&] {
            QSqlQuery q("SELECT count(*) FROM history_thumbnails",historyDatabase(history));
            return q.next() ? q.value(0).toInt() : -1;
        };
        QCOMPARE(count(),2);
        QVERIFY(history.remove(image)); QCOMPARE(count(),1);
        QVERIFY(provider.requestImage(QString::number(photoVisit),nullptr,{}).isNull());
        QVERIFY(history.clear()); QCOMPARE(count(),0);
    }
    void scalingAndTransparency() {
        s->playlist.open({sample("bands.jpg")}); QVERIFY(ready(*s,"image"));
        s->settings.set("lockAspect",false); s->window->resize(180,180);
        auto *image=s->window->rootObject()->findChild<QQuickItem *>("imageSurface"); QVERIFY(image);
        s->settings.set("scaling","fit"); QTRY_VERIFY(image->height()<104 && image->width()==180);
        s->settings.set("scaling","fill"); QTRY_VERIFY(image->width()>310 && image->height()==180);
        s->settings.set("scaling","stretch"); QTRY_COMPARE(image->size(),QSizeF(180,180));
        s->settings.set("lockAspect",true);
        s->playlist.open({sample("portrait.png")}); QVERIFY(ready(*s,"image"));
        s->settings.set("background","solid");
        QTRY_VERIFY(([&]{auto frame=displayed(*s); return !frame.isNull() &&
            frame.pixelColor(frame.width()*3/4,frame.height()/2).rgb()==QColor("#282a2b").rgb();})());
        s->settings.set("background","transparent");
    }
    void decoderPreferences_data() {
        QTest::addColumn<QString>("mode");
        QTest::newRow("automatic copy-back")<<QString("auto-copy");
        QTest::newRow("preferred D3D11 copy-back")<<QString("d3d11va-copy");
    }
    void decoderPreferences() {
        QFETCH(QString,mode);
        s->settings.set("hwdec",mode); s->playlist.open({sample("main10.mkv")}); QVERIFY(ready(*s,"video"));
        QTRY_VERIFY(([&]{auto frame=displayed(*s);return !frame.isNull() &&
            frame.pixelColor(frame.width()/8,frame.height()/16).red()>140;})());
        qInfo().noquote()<<"Requested"<<mode<<"; hwdec-current ="<<(s->player.decoder().isEmpty()?"none":s->player.decoder());
        s->settings.set("hwdec","no");
    }
    void subtitlesAndAudio() {
        s->playlist.open({sample("tracks.mkv")}); QVERIFY(ready(*s,"video")); QTRY_COMPARE(s->player.tracks().size(),3);
        // Exercise mpv track switching on machines without an audio endpoint.
        QCOMPARE(mpv_set_property_string(s->player.handle(),"ao","null"),0);
        s->playlist.open({sample("tracks.mkv")}); QVERIFY(ready(*s,"video"));
        s->player.selectTrack("audio",2);
        QTRY_VERIFY(([&]{for (const auto &t:s->player.tracks()) {
            auto m=t.toMap(); if (m["type"]=="audio" && m["id"]==2 && m["selected"].toBool()) return true;
        }return false;})());
        s->player.addSubtitle(sample("captions.srt")); QTRY_COMPARE(s->player.tracks().size(),4);
        s->media.drop({QUrl::fromLocalFile(sample("captions.ass"))}); QTRY_COMPARE(s->player.tracks().size(),5);
    }
    void failuresAndRapidReplacement() {
        QFile bad(temp.filePath("broken.mp4")); QVERIFY(bad.open(QIODevice::WriteOnly)); bad.write("invalid"); bad.close();
        s->playlist.open({bad.fileName()}); QTRY_COMPARE(s->media.kind(),QString("error")); QVERIFY(!s->media.error().isEmpty());
        s->playlist.open({temp.filePath("missing.jpg")}); QCOMPARE(s->media.kind(),QString("error"));
        for (int i=0;i<80;++i) {
            s->playlist.open({sample(i%2?"main10.mkv":"animated.gif")});
            QCoreApplication::processEvents();
        }
        s->playlist.open({sample("hevc.mp4")}); QVERIFY(ready(*s,"video"));
        s->playlist.open({sample("portrait.png")}); QVERIFY(ready(*s,"image"));
        QCOMPARE(s->images.frame().size(),QSize(90,160));
    }
    void repeatedDecodedFiles() {
        auto footprint=[] {
#ifdef Q_OS_LINUX
            QFile status("/proc/self/status"); status.open(QIODevice::ReadOnly);
            for (const QByteArray &line:status.readAll().split('\n'))
                if (line.startsWith("VmRSS:")) return QString::fromLatin1(line.simplified())+"; descriptors "+
                    QString::number(QDir("/proc/self/fd").entryList(QDir::AllEntries|QDir::NoDotAndDotDot).size());
#elif defined(Q_OS_WIN)
            DWORD handles=0; GetProcessHandleCount(GetCurrentProcess(),&handles);
            return QString("Process handles %1").arg(handles);
#endif
            return QString{};
        };
        for (int cycle=0;cycle<30;++cycle) {
            s->playlist.open({sample("main10.mkv")}); QVERIFY(ready(*s,"video"));
            s->playlist.open({sample("large.jpg")}); QVERIFY(ready(*s,"image"));
            if (cycle==4 || cycle==29) qInfo().noquote()<<"After"<<cycle+1<<"pairs:"<<footprint();
        }
    }
    void preferences() {
        s->settings.set("edgeWidth",999); QCOMPARE(s->settings.value("edgeWidth").toInt(),16);
        s->settings.set("scaling","invalid"); QCOMPARE(s->settings.value("scaling").toString(),QString("fit"));
        QVERIFY(!s->settings.setShortcut("fit","Ctrl+O").isEmpty());
        QVERIFY(s->settings.setShortcut("fit","Ctrl+J").isEmpty());
        Settings read; QCOMPARE(read.value("edgeWidth").toInt(),16);
        QVERIFY(read.shortcuts()==s->settings.shortcuts());
        s->settings.restoreDefaults(); QCOMPARE(s->settings.value("edgeWidth").toInt(),7);
    }
#ifdef Q_OS_WIN
    void nativeHitTesting() {
        HWND hwnd=reinterpret_cast<HWND>(s->window->winId()); RECT r{};
        QVERIFY(GetWindowRect(hwnd,&r)); const int x=(r.left+r.right)/2,y=(r.top+r.bottom)/2;
        struct Point { int x,y,hit; };
        for (auto p : {Point{r.left,y,HTLEFT}, {r.right-1,y,HTRIGHT}, {x,r.top,HTTOP}, {x,r.bottom-1,HTBOTTOM},
             {r.left,r.top,HTTOPLEFT},{r.right-1,r.top,HTTOPRIGHT},{r.left,r.bottom-1,HTBOTTOMLEFT},
             {r.right-1,r.bottom-1,HTBOTTOMRIGHT},{x,y,HTCLIENT}})
            QCOMPARE(int(SendMessageW(hwnd,WM_NCHITTEST,0,MAKELPARAM(p.x,p.y))),p.hit);
    }
#endif
    void cleanupTestCase() { s.reset(); QCursor::setPos(originalCursor); }
};
int main(int argc,char **argv) {
    configureGraphics(); QApplication app(argc,argv); std::setlocale(LC_NUMERIC,"C");
    app.setQuitOnLastWindowClosed(false); configureApplication();
    ViewerTests test; return QTest::qExec(&test,argc,argv);
}
#include "viewer_test.moc"
