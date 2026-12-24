// 唯一实现源：窗口（全部 inline，三形态共用）
#include <winpp/ui/window.hpp>

#include <memory>
#include <utility>

namespace winpp {
namespace detail {
struct InternalWindowHandle : InternalHandleBase {
    winpp::ui::window m_window;
    explicit InternalWindowHandle(winpp::ui::window&& w) : m_window(std::move(w)) {}
    bool IsAlive() const noexcept override { return m_window.IsValid(); }
};
}  // namespace detail

namespace ui {

namespace detail {

inline const wchar_t* window_class_name() {
    return L"WinppWindowClass";
}

}  // namespace detail

inline window::window(window&& other) noexcept
    : m_hWnd(other.m_hWnd), m_selfHandleID(other.m_selfHandleID),
      m_mapHandlers(std::move(other.m_mapHandlers)) {
    other.m_hWnd = nullptr;
    other.m_selfHandleID = 0;
    if (m_hWnd != nullptr) {
        ::SetWindowLongPtrW(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    }
}

inline window& window::operator=(window&& other) noexcept {
    if (this != &other) {
        if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::DestroyWindow(m_hWnd);
        m_hWnd = other.m_hWnd;
        m_selfHandleID = other.m_selfHandleID;
        m_mapHandlers = std::move(other.m_mapHandlers);
        other.m_hWnd = nullptr;
        other.m_selfHandleID = 0;
        if (m_hWnd != nullptr) {
            ::SetWindowLongPtrW(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        }
    }
    return *this;
}

inline window::~window() {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) {
        ::DestroyWindow(m_hWnd);
    }
    m_hWnd = nullptr;
}

inline bool window::IsValid() const noexcept {
    return m_hWnd != nullptr && ::IsWindow(m_hWnd) != 0;
}

inline void window::show(int cmd) noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::ShowWindow(m_hWnd, cmd);
}

inline void window::hide() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::ShowWindow(m_hWnd, SW_HIDE);
}

inline void window::close() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::PostMessageW(m_hWnd, WM_CLOSE, 0, 0);
}

inline void window::SetTitle(StringView title) {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return;
    const winpp::WideString w(title);
    ::SetWindowTextW(m_hWnd, w.c_str());
}

inline void window::on(UINT msg, handler h) {
    std::lock_guard<std::mutex> lock(m_mtx);
    m_mapHandlers[msg] = std::move(h);
}

inline void window::off(UINT msg) {
    std::lock_guard<std::mutex> lock(m_mtx);
    m_mapHandlers.erase(msg);
}

inline int window::run() {
    MSG msg;
    while (::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

inline LRESULT CALLBACK window::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        window* self = static_cast<window*>(cs->lpCreateParams);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hWnd = hwnd;
    }

    window* self = reinterpret_cast<window*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self != nullptr) {
        return self->dispatch(msg, wp, lp);
    }
    return ::DefWindowProcW(hwnd, msg, wp, lp);
}

inline LRESULT window::dispatch(UINT msg, WPARAM wp, LPARAM lp) {
    // 在锁内只拷贝任务函数，释放锁后再执行；处理器内部 on/off 不会破坏正在执行的函数对象。
    handler cb;
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        std::unordered_map<UINT, handler>::iterator it = m_mapHandlers.find(msg);
        if (it != m_mapHandlers.end()) cb = it->second;
    }
    if (cb) {
        winpp::handle self = winpp::detail::cloneHandle(m_selfHandleID, winpp::HandleKind::window);
        return cb(std::move(self), msg, wp, lp);
    }
    if (msg == WM_DESTROY) {
        ::PostQuitMessage(0);
    }
    return ::DefWindowProcW(m_hWnd, msg, wp, lp);
}

inline result<handle> window::create(const WindowOptions& opts) {
    static bool registered = false;
    const HINSTANCE hInst = ::GetModuleHandleW(nullptr);

    if (!registered) {
        WNDCLASSEXW wc;
        ::ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = &window::wnd_proc;
        wc.hInstance = hInst;
        wc.hCursor = ::LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));  // IDC_ARROW
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        wc.lpszClassName = detail::window_class_name();
        if (::RegisterClassExW(&wc) == 0) {
            return winpp::CaptureLastError("RegisterClassExW");
        }
        registered = true;
    }

    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;
    int w = opts.width;
    int h = opts.height;

    if (opts.center) {
        RECT rc;
        rc.left = 0;
        rc.top = 0;
        rc.right = w;
        rc.bottom = h;
        ::AdjustWindowRectEx(&rc, static_cast<DWORD>(opts.style), FALSE, 0);
        w = rc.right - rc.left;
        h = rc.bottom - rc.top;
        x = (::GetSystemMetrics(SM_CXSCREEN) - w) / 2;
        y = (::GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    }

    window self;
    const winpp::WideString wtitle(opts.title);

    const HWND hwnd = ::CreateWindowExW(
        0,
        detail::window_class_name(),
        wtitle.c_str(),
        static_cast<DWORD>(opts.style),
        x, y, w, h,
        nullptr, nullptr, hInst, &self);

    if (hwnd == nullptr) {
        return winpp::CaptureLastError("CreateWindowExW");
    }
    self.m_hWnd = hwnd;

    winpp::handle wh = winpp::detail::makeHandle<winpp::detail::InternalWindowHandle>(
        winpp::HandleKind::window, std::move(self));
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(wh, winpp::HandleKind::window);
    if (p) p->m_window.m_selfHandleID = wh.HandleID;
    return wh;
}

inline int MessageLoop() {
    MSG msg;
    while (::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

}  // namespace ui
}  // namespace winpp
