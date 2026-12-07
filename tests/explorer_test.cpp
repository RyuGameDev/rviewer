#include "core/Session.h"
#include "platform/ExplorerOpen.h"
#include <QApplication>
#include <QDir>
#include <QQmlContext>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QTimer>
#include <QtTest>
#include <clocale>
#include <windows.h>
#include <shlobj.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace {
HRESULT openSelection(REFCLSID id, const QStringList &paths) {
    ComPtr<IDropTarget> target;
    HRESULT hr = CoCreateInstance(id, nullptr, CLSCTX_LOCAL_SERVER, IID_PPV_ARGS(target.GetAddressOf()));
    if (FAILED(hr)) return hr;
    QList<PIDLIST_ABSOLUTE> pidls;
    for (const QString &path : paths) {
        const auto native = QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath()).toStdWString();
        PIDLIST_ABSOLUTE pidl = ILCreateFromPathW(native.c_str());
        if (!pidl) { hr = HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND); break; }
        pidls.append(pidl);
    }
    ComPtr<IDataObject> data;
    if (SUCCEEDED(hr) && !pidls.isEmpty()) {
        ComPtr<IShellFolder> folder;
        hr = SHBindToParent(pidls.first(), IID_PPV_ARGS(folder.GetAddressOf()), nullptr);
        if (SUCCEEDED(hr)) {
            QList<PCUITEMID_CHILD> children;
            for (auto pidl : pidls) children.append(ILFindLastID(pidl));
            hr = folder->GetUIObjectOf(nullptr, UINT(children.size()), children.data(), __uuidof(IDataObject),
                                       nullptr, reinterpret_cast<void **>(data.GetAddressOf()));
        }
    }
    for (auto pidl : pidls) CoTaskMemFree(pidl);
    if (FAILED(hr) || !data) return FAILED(hr) ? hr : E_INVALIDARG;
    DWORD effect = DROPEFFECT_COPY;
    return target->Drop(data.Get(), 0, {}, &effect);
}

QList<ViewerWindow *> visibleViewers() {
    QList<ViewerWindow *> viewers;
    for (auto *window : QGuiApplication::topLevelWindows())
        if (auto *viewer = qobject_cast<ViewerWindow *>(window); viewer && viewer->isVisible()) viewers.append(viewer);
    return viewers;
}
}

class ExplorerTests : public QObject {
    Q_OBJECT
public:
    CLSID classId{};
private slots:
    void independentSelections() {
        const QDir media(QStringLiteral(RV_MEDIA_DIR));
        const auto a = media.filePath("bands.jpg");
        const auto b = media.filePath("portrait.png");
        const auto c = media.filePath("main10.mkv");
        QCOMPARE(openSelection(classId,{a}), S_OK);
        QCOMPARE(visibleViewers().size(), 1);
        auto *first = visibleViewers().first();
        QTRY_VERIFY(first->title().startsWith("bands.jpg"));
        QCOMPARE(openSelection(classId,{b}), S_OK);
        auto others = visibleViewers(); others.removeAll(first);
        QCOMPARE(others.size(), 1);
        auto *second = others.first();
        QTRY_VERIFY(second->title().startsWith("portrait.png"));
        QCOMPARE(openSelection(classId,{a,c}), S_OK);
        others = visibleViewers(); others.removeAll(first); others.removeAll(second);
        QCOMPARE(others.size(), 1);
        auto *group = others.first();
        QTRY_VERIFY(group->title().startsWith("bands.jpg"));
        auto *playlist = qobject_cast<Playlist *>(group->rootContext()->contextProperty("playlist").value<QObject *>());
        QVERIFY(playlist);
        QCOMPARE(playlist->count(), 2);
        QVERIFY(QTest::qWaitForWindowExposed(group));
        group->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(group));
        QTest::keyClick(group, Qt::Key_PageDown);
        QTRY_VERIFY(group->title().startsWith("main10.mkv"));
        QVERIFY(first->title().startsWith("bands.jpg"));
        QVERIFY(second->title().startsWith("portrait.png"));
        second->close();
        QTRY_COMPARE(visibleViewers().size(), 2);
        group->close();
        QTRY_COMPARE(visibleViewers().size(), 1);
        QCOMPARE(visibleViewers().first(), first);
        first->close();
    }
};

int main(int argc, char **argv) {
    configureGraphics(); QApplication app(argc,argv); std::setlocale(LC_NUMERIC,"C");
    configureApplication();
    if (app.arguments().value(1)=="--dispatch") {
        if (FAILED(OleInitialize(nullptr))) return 1;
        HRESULT hr = openSelection(viewerOpenClsid, app.arguments().mid(2));
        OleUninitialize();
        if (FAILED(hr)) qWarning("Open verb failed with HRESULT 0x%08lx",static_cast<unsigned long>(hr));
        return FAILED(hr) ? 1 : 0;
    }
    QStandardPaths::setTestModeEnabled(true);
    QTemporaryDir temp;
    if (!temp.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,temp.path());
    ExplorerTests tests;
    if (FAILED(CoCreateGuid(&tests.classId))) return 1;
    int result = 1;
    QTimer::singleShot(0, &app, [&] {
        result = QTest::qExec(&tests,app.arguments());
        if (result) app.quit();
    });
    return runExplorerServer(app, tests.classId) == 0 ? result : 1;
}
#include "explorer_test.moc"
