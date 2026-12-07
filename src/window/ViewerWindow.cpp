#include "ViewerWindow.h"
#include "Geometry.h"
#include "core/Settings.h"
#include <QGuiApplication>
#include <QScreen>
#include <QScopedValueRollback>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QEnterEvent>
#include <cmath>
#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#endif

ViewerWindow::ViewerWindow(Settings &settings) : m_settings(settings) {
    setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint |
             Qt::WindowMinMaxButtonsHint | Qt::NoDropShadowWindowHint);
    setColor(Qt::transparent);
    setResizeMode(SizeRootObjectToView);
    connect(this, &QWindow::visibilityChanged, this, &ViewerWindow::fullChanged);
    connect(this, &QWindow::visibilityChanged, this, [this](Visibility state) {
        if (state == Windowed) applyPendingGeometry();
    }, Qt::QueuedConnection);
    connect(&settings, &Settings::updated, this, [this](const QString &key) {
        if (key == "onTop") applyOnTop();
        if (key == "lockAspect" && m_settings.value(key).toBool()) setMediaSize(m_mediaSize);
    });
}
QRect ViewerWindow::workArea() const { return screen()->availableGeometry(); }
void ViewerWindow::prepare() {
    auto *s = QGuiApplication::screenAt(QCursor::pos());
    if (!s) s = QGuiApplication::primaryScreen();
    QPoint center = s->availableGeometry().center();
    if (m_settings.value("position") == "remember") {
        const auto saved = m_settings.savedCenter(center);
        if (auto *remembered = QGuiApplication::screenAt(saved)) { s = remembered; center = saved; }
    }
    setScreen(s);
    setGeometry(Geometry::place({392,236}, 1, s->availableGeometry(), center, 0.9, false));
    create();
#ifdef Q_OS_WIN
    const HWND hwnd = reinterpret_cast<HWND>(winId());
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style = (style & ~WS_CAPTION) | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU;
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    // DWM ignores unsupported attributes on Windows 10. No visible fallback frame is needed.
    const DWORD square = 1, none = 0xfffffffe;
    DwmSetWindowAttribute(hwnd, 33, &square, sizeof(square));
    DwmSetWindowAttribute(hwnd, 34, &none, sizeof(none));
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
#endif
    applyOnTop();
}
void ViewerWindow::applyOnTop() {
#ifdef Q_OS_WIN
    SetWindowPos(reinterpret_cast<HWND>(winId()), m_settings.value("onTop").toBool() ? HWND_TOPMOST : HWND_NOTOPMOST,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
#else
    setFlag(Qt::WindowStaysOnTopHint, m_settings.value("onTop").toBool());
#endif
}
void ViewerWindow::setMediaSize(QSize size) {
    m_mediaSize = size;
    if (size.isEmpty()) return;
    emit imageViewReset();
    applyMediaGeometry();
}
void ViewerWindow::fit(bool original) {
    m_manualSize = {};
    emit imageViewReset();
    applyMediaGeometry(original);
}
void ViewerWindow::applyMediaGeometry(bool original) {
    if (m_mediaSize.isEmpty()) return;
    if (m_resizing || visibility() == Maximized || visibility() == Minimized) {
        m_pendingOriginalSize = original;
        return;
    }
    m_pendingOriginalSize.reset();
    const auto area = workArea();
    const QPoint windowCenter = full() ? m_fullscreenCenter : geometry().center();
    const QPoint center = m_settings.value("position") == "monitor" ? area.center() : windowCenter;
    QRect next;
    if (m_manualSize.isEmpty()) {
        next = Geometry::place(m_mediaSize, devicePixelRatio(), area, center,
                               m_settings.value("initialFit").toDouble() / 100., original);
    } else {
        const QSizeF target = m_settings.value("lockAspect").toBool()
            ? Geometry::sizeForManualWindow(m_mediaSize, m_manualSize) : QSizeF(m_manualSize);
        next = Geometry::place(target, 1, area, center, 1, false);
    }
    if (full()) m_restore = next;
    else {
        QScopedValueRollback<bool> settingGeometry(m_settingMediaGeometry,true);
        setGeometry(next);
    }
}
void ViewerWindow::applyPendingGeometry() {
    if (m_pendingOriginalSize.has_value()) applyMediaGeometry(*m_pendingOriginalSize);
}
void ViewerWindow::wheel(double steps) {
    if (visibility() != Windowed || !std::isfinite(steps) || steps == 0) return;
    const double factor = std::pow(1.0 + m_settings.value("wheelStep").toDouble() / 100., std::clamp(steps,-8.,8.));
    QSizeF target = QSizeF(size()) * factor;
    if (m_settings.value("lockAspect").toBool() && !m_mediaSize.isEmpty())
        target.setHeight(target.width() * m_mediaSize.height() / m_mediaSize.width());
    if (target.width() < 1 || target.height() < 1) return;
    const QRect next = Geometry::place(target, 1, workArea(), geometry().center(), 1, false);
    if (next.size() != size()) m_manualSize = next.size();
    setGeometry(next);
}
void ViewerWindow::toggleFullscreen() {
    if (full()) {
        showNormal();
        if (!m_restore.isEmpty()) {
            if (QGuiApplication::screenAt(m_restore.center())) setGeometry(m_restore);
            else setGeometry(Geometry::place(m_restore.size(), 1, workArea(), workArea().center(), 1, false));
        }
    } else {
        m_restore = geometry();
        m_fullscreenCenter = m_restore.center();
        showFullScreen();
    }
}
QRect ViewerWindow::historyBounds() const {
    if (full()) return m_restore;
    return visibility() == Windowed ? geometry() : QRect{};
}
void ViewerWindow::restoreHistoryBounds(QRect bounds) {
    if (bounds.isEmpty()) return;
    auto *target = QGuiApplication::screenAt(bounds.center());
    if (!target) target = screen();
    if (visibility() != Windowed) showNormal();
    setScreen(target);
    const auto area = target->availableGeometry();
    const auto center = area.intersects(bounds) ? bounds.center() : area.center();
    const auto next = Geometry::place(bounds.size(), 1, area, center, 1, false);
    m_manualSize = next.size();
    setGeometry(next);
}
void ViewerWindow::savePosition() { m_settings.saveCenter(full() ? m_restore.center() : geometry().center()); }
void ViewerWindow::moveMedia() { if (!full()) startSystemMove(); }

void ViewerWindow::closeEvent(QCloseEvent *event) {
    QQuickView::closeEvent(event);
    if (event->isAccepted()) emit closed();
}

bool ViewerWindow::event(QEvent *e) {
    if (e->type()==QEvent::MouseMove) {
        const auto point=static_cast<QMouseEvent *>(e)->globalPosition();
        if (point!=m_pointer) { m_pointer=point; emit pointerMoved(); }
    } else if (e->type()==QEvent::Enter || e->type()==QEvent::TouchBegin) {
        emit pointerMoved();
    }
    return QQuickView::event(e);
}

bool ViewerWindow::nativeEvent(const QByteArray &type, void *data, qintptr *result) {
#ifdef Q_OS_WIN
    const MSG *msg = static_cast<MSG *>(data);
    RECT rect{};
    const HWND hwnd = msg->hwnd;
    const auto asRect = [](const RECT &r) { return QRect(r.left, r.top, r.right-r.left, r.bottom-r.top); };
    const auto monitor = [&] {
        MONITORINFO info{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info);
        return info;
    };
    switch (msg->message) {
    case WM_MOUSEWHEEL: {
        // Windows can encode a touchpad pinch as Ctrl+wheel without pressing the
        // physical Ctrl key. Qt 6.8 otherwise queries only the keyboard state.
        if (!(GET_KEYSTATE_WPARAM(msg->wParam) & MK_CONTROL) || (GetKeyState(VK_CONTROL) & 0x8000))
            break;
        POINT point{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
        if (!ScreenToClient(hwnd, &point)) break;
        const QPointF local = QPointF(point.x, point.y) / devicePixelRatio();
        if (!QRectF(QPointF(), size()).contains(local)) break;
        QWheelEvent wheelEvent(local, mapToGlobal(local), {}, {0, GET_WHEEL_DELTA_WPARAM(msg->wParam)},
                               QGuiApplication::mouseButtons(),
                               QGuiApplication::queryKeyboardModifiers() | Qt::ControlModifier,
                               Qt::NoScrollPhase, false);
        wheelEvent.ignore();
        QCoreApplication::sendEvent(this, &wheelEvent);
        if (!wheelEvent.isAccepted()) break;
        *result = 0;
        return true;
    }
    case WM_WINDOWPOSCHANGING:
        // DefWindowProc enforces space for a sizing frame even though WM_NCCALCSIZE
        // makes this entire window client area. Preserve the computed media bounds.
        if (m_settingMediaGeometry && !(reinterpret_cast<WINDOWPOS *>(msg->lParam)->flags & SWP_NOSIZE)) {
            *result=0;
            return true;
        }
        break;
    case WM_NCCALCSIZE:
        *result = 0; return true;
    case WM_NCHITTEST: {
        if (full() || IsZoomed(hwnd)) break;
        GetWindowRect(hwnd, &rect);
        const QPoint local(GET_X_LPARAM(msg->lParam) - rect.left, GET_Y_LPARAM(msg->lParam) - rect.top);
        const int band = MulDiv(m_settings.value("edgeWidth").toInt(), GetDpiForWindow(hwnd), 96);
        const int edge = Geometry::hit(local, asRect(rect).size(), band);
        switch (edge) {
        case Geometry::Left: *result=HTLEFT; break;
        case Geometry::Right: *result=HTRIGHT; break;
        case Geometry::Top: *result=HTTOP; break;
        case Geometry::Bottom: *result=HTBOTTOM; break;
        case Geometry::Left|Geometry::Top: *result=HTTOPLEFT; break;
        case Geometry::Right|Geometry::Top: *result=HTTOPRIGHT; break;
        case Geometry::Left|Geometry::Bottom: *result=HTBOTTOMLEFT; break;
        case Geometry::Right|Geometry::Bottom: *result=HTBOTTOMRIGHT; break;
        default: *result=HTCLIENT;
        }
        return true;
    }
    case WM_SETCURSOR:
        if (LOWORD(msg->lParam) >= HTLEFT && LOWORD(msg->lParam) <= HTBOTTOMRIGHT) {
            *result = DefWindowProcW(hwnd, msg->message, msg->wParam, msg->lParam);
            return true;
        }
        break;
    case WM_ENTERSIZEMOVE:
        m_resizing = false;
        GetWindowRect(hwnd,&rect); m_dragBounds=asRect(rect); break;
    case WM_EXITSIZEMOVE: {
        // Moves also enter this loop. Remember only a completed resize, in Qt logical pixels.
        RECT client{};
        if (m_resizing && !full() && !IsZoomed(hwnd) && !IsIconic(hwnd) &&
            GetWindowRect(hwnd, &rect) && asRect(rect).size() != m_dragBounds.size() && GetClientRect(hwnd, &client)) {
            const QSize logicalSize = (QSizeF(asRect(client).size()) / devicePixelRatio()).toSize();
            if (!logicalSize.isEmpty()) m_manualSize = logicalSize;
        }
        m_resizing = false;
        m_dragBounds={};
        applyPendingGeometry();
        break;
    }
    case WM_SIZING: {
        m_resizing = true;
        if (full() || m_mediaSize.isEmpty() || !m_settings.value("lockAspect").toBool()) break;
        static constexpr int edges[]{0,1,2,4,5,6,8,9,10}; // WMSZ_LEFT through WMSZ_BOTTOMRIGHT
        if (msg->wParam >= std::size(edges)) break;
        auto *proposed = reinterpret_cast<RECT *>(msg->lParam);
        GetWindowRect(hwnd,&rect);
        const QRect initial = m_dragBounds.isEmpty() ? asRect(rect) : m_dragBounds;
        const QRect next = Geometry::resize(asRect(*proposed), initial, edges[msg->wParam],
            double(m_mediaSize.width()) / m_mediaSize.height(), asRect(monitor().rcWork).size(),
            MulDiv(24, GetDpiForWindow(hwnd), 96));
        *proposed = {next.x(), next.y(), next.x()+next.width(), next.y()+next.height()};
        *result=TRUE; return true;
    }
    case WM_GETMINMAXINFO: {
        auto *limits = reinterpret_cast<MINMAXINFO *>(msg->lParam);
        const auto info = monitor();
        limits->ptMinTrackSize = {1,1};
        limits->ptMaxPosition = {info.rcWork.left-info.rcMonitor.left,info.rcWork.top-info.rcMonitor.top};
        limits->ptMaxSize = {info.rcWork.right-info.rcWork.left,info.rcWork.bottom-info.rcWork.top};
        *result=0; return true;
    }
    case WM_DPICHANGED:
        // Qt's per-monitor-v2 platform plugin applies the suggested RECT and updates its DPR.
        m_dragBounds={}; break;
    }
#endif
    return QQuickView::nativeEvent(type,data,result);
}
