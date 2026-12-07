#include "ExplorerOpen.h"
#include "core/Session.h"
#include <QApplication>
#include <list>
#include <string>
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <wrl/implements.h>

namespace {
using Microsoft::WRL::ClassicCom;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Make;
using Microsoft::WRL::RuntimeClass;
using Microsoft::WRL::RuntimeClassFlags;

QStringList fileDropPaths(IDataObject *data) {
    FORMATETC format{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    STGMEDIUM medium{};
    QStringList paths;
    if (FAILED(data->GetData(&format, &medium))) return paths;
    const auto drop = reinterpret_cast<HDROP>(medium.hGlobal);
    const UINT count = DragQueryFileW(drop, 0xffffffff, nullptr, 0);
    for (UINT i = 0; i < count; ++i) {
        const UINT length = DragQueryFileW(drop, i, nullptr, 0);
        std::wstring buffer(length + 1, L'\0');
        if (length && DragQueryFileW(drop, i, buffer.data(), length + 1) == length)
            paths.append(QString::fromWCharArray(buffer.data(), length));
    }
    ReleaseStgMedium(&medium);
    return paths;
}

HRESULT selectedPaths(IDataObject *data, QStringList &paths) {
    paths = fileDropPaths(data);
    if (!paths.isEmpty()) return S_OK;
    // Some Shell folders expose item identifiers rather than a file-drop list.
    ComPtr<IShellItemArray> selection;
    HRESULT hr = SHCreateShellItemArrayFromDataObject(data, IID_PPV_ARGS(selection.GetAddressOf()));
    if (FAILED(hr)) return hr;
    DWORD count = 0;
    hr = selection->GetCount(&count);
    if (FAILED(hr)) return hr;
    for (DWORD i = 0; i < count; ++i) {
        ComPtr<IShellItem> item;
        if (FAILED(selection->GetItemAt(i, item.GetAddressOf()))) continue;
        PWSTR path = nullptr;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
            paths.append(QString::fromWCharArray(path));
            CoTaskMemFree(path);
        }
    }
    return S_OK;
}

void releaseServer() {
    // At zero COM suspends new activations before we leave the message loop.
    if (CoReleaseServerProcess() == 0) QCoreApplication::quit();
}

class ViewerWindows : public QObject {
public:
    HRESULT open(const QStringList &paths) {
        if (paths.isEmpty()) return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        auto current = m_sessions.emplace(m_sessions.end());
        if (!current->show()) {
            m_sessions.erase(current);
            return E_FAIL;
        }

        CoAddRefServerProcess();
        connect(current->window.get(), &ViewerWindow::closed, this, [this, current] {
            m_sessions.erase(current);
            releaseServer();
        }, Qt::ConnectionType(Qt::QueuedConnection | Qt::SingleShotConnection));
        current->playlist.open(paths);
        current->window->raise();
        current->window->requestActivate();
        return S_OK;
    }

private:
    std::list<Session> m_sessions;
};

class SelectionTarget final : public RuntimeClass<RuntimeClassFlags<ClassicCom>, IDropTarget> {
public:
    explicit SelectionTarget(ViewerWindows &windows) : m_windows(windows) { CoAddRefServerProcess(); }
    ~SelectionTarget() override { releaseServer(); }

    IFACEMETHODIMP DragEnter(IDataObject *, DWORD, POINTL, DWORD *effect) override {
        return acceptCopy(effect);
    }
    IFACEMETHODIMP DragOver(DWORD, POINTL, DWORD *effect) override { return acceptCopy(effect); }
    IFACEMETHODIMP DragLeave() override { return S_OK; }

    IFACEMETHODIMP Drop(IDataObject *data, DWORD, POINTL, DWORD *effect) override {
        if (!data || !effect) return E_POINTER;
        const DWORD allowed = *effect;
        *effect = DROPEFFECT_NONE;
        QStringList paths;
        HRESULT hr = selectedPaths(data, paths);
        if (FAILED(hr)) return hr;
        hr = m_windows.open(paths);
        if (SUCCEEDED(hr)) *effect = allowed & DROPEFFECT_COPY;
        return hr;
    }

private:
    static HRESULT acceptCopy(DWORD *effect) {
        if (!effect) return E_POINTER;
        *effect &= DROPEFFECT_COPY;
        return S_OK;
    }
    ViewerWindows &m_windows;
};

class OpenFactory final : public RuntimeClass<RuntimeClassFlags<ClassicCom>, IClassFactory> {
public:
    explicit OpenFactory(ViewerWindows &windows) : m_windows(windows) {}
    IFACEMETHODIMP CreateInstance(IUnknown *outer, REFIID iid, void **result) override {
        if (!result) return E_POINTER;
        *result = nullptr;
        if (outer) return CLASS_E_NOAGGREGATION;
        const auto target = Make<SelectionTarget>(m_windows);
        return target ? target->QueryInterface(iid, result) : E_OUTOFMEMORY;
    }
    IFACEMETHODIMP LockServer(BOOL lock) override {
        if (lock) CoAddRefServerProcess();
        else releaseServer();
        return S_OK;
    }
private:
    ViewerWindows &m_windows;
};
}

int runExplorerServer(QApplication &app, const CLSID &classId) {
    if (FAILED(OleInitialize(nullptr))) return 1;
    int exitCode = 1;
    {
        ViewerWindows windows;
        const auto factory = Make<OpenFactory>(windows);
        DWORD registration = 0;
        if (factory && SUCCEEDED(CoRegisterClassObject(classId, factory.Get(), CLSCTX_LOCAL_SERVER,
                                                       REGCLS_MULTIPLEUSE, &registration))) {
            app.setQuitOnLastWindowClosed(false);
            exitCode = app.exec();
            CoRevokeClassObject(registration);
        }
    }
    OleUninitialize();
    return exitCode;
}
