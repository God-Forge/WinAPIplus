// 唯一实现源：窗口（全部 inline，三形态共用）
#include <winpp/ui/window.hpp>

namespace winpp {
namespace ui {

namespace detail {

inline const wchar_t* window_class_name() {
    return L"WinppWindowClass";
}

}  // namespace detail

inline Window::Window(Window&& other) noexcept
    : m_hWnd(other.m_hWnd), m_mapHandlers(std::move(other.m_mapHandlers)) {
    other.m_hWnd = nullptr;
    if (m_hWnd != nullptr) {
        ::SetWindowLongPtrW(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    }
}

inline Window& Window::operator=(Window&& other) noexcept {
    if (this != &other) {
        if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::DestroyWindow(m_hWnd);
        m_hWnd = other.m_hWnd;
        m_mapHandlers = std::move(other.m_mapHandlers);
        other.m_hWnd = nullptr;
        if (m_hWnd != nullptr) {
            ::SetWindowLongPtrW(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        }
    }
    return *this;
}

inline Window::~Window() {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) {
        ::DestroyWindow(m_hWnd);
    }
    m_hWnd = nullptr;
}

inline bool Window::IsValid() const noexcept {
    return m_hWnd != nullptr && ::IsWindow(m_hWnd) != 0;
}

inline void Window::Show(int cmd) noexcept {
    if (m_hWnd != nullptr) ::ShowWindow(m_hWnd, cmd);
}

inline void Window::Hide() noexcept {
    if (m_hWnd != nullptr) ::ShowWindow(m_hWnd, SW_HIDE);
}

inline void Window::Close() noexcept {
    if (m_hWnd != nullptr) ::PostMessageW(m_hWnd, WM_CLOSE, 0, 0);
}

inline void Window::SetTitle(StringView title) {
    if (m_hWnd == nullptr) return;
    const winpp::WideString w(title);
    ::SetWindowTextW(m_hWnd, w.c_str());
}

inline void Window::On(UINT msg, handler h) {
    m_mapHandlers[msg] = std::move(h);
}

inline void Window::Off(UINT msg) {
    m_mapHandlers.erase(msg);
}

inline int Window::Run() {
    MSG msg;
    while (::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

inline LRESULT CALLBACK Window::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        Window* self = static_cast<Window*>(cs->lpCreateParams);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hWnd = hwnd;
    }

    Window* self = reinterpret_cast<Window*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self != nullptr) {
        return self->dispatch(msg, wp, lp);
    }
    return ::DefWindowProcW(hwnd, msg, wp, lp);
}

inline LRESULT Window::dispatch(UINT msg, WPARAM wp, LPARAM lp) {
    std::unordered_map<UINT, handler>::iterator it = m_mapHandlers.find(msg);
    if (it != m_mapHandlers.end() && it->second) {
        return it->second(*this, msg, wp, lp);
    }
    if (msg == WM_DESTROY) {
        ::PostQuitMessage(0);
    }
    return ::DefWindowProcW(m_hWnd, msg, wp, lp);
}

inline Result<Window> Window::Create(const WindowOptions& opts) {
    static bool registered = false;
    const HINSTANCE hInst = ::GetModuleHandleW(nullptr);

    if (!registered) {
        WNDCLASSEXW wc;
        ::ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = &Window::wnd_proc;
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

    Window self;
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
    return self;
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
