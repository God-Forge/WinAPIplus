// 唯一实现源：控件（全部 inline）
#include <winpp/ui/controls.hpp>
#include <winpp/ui/window.hpp>

#include <memory>
#include <utility>

namespace winpp {
namespace detail {
struct InternalButtonHandle : InternalHandleBase {
    winpp::ui::button m_control;
    explicit InternalButtonHandle(winpp::ui::button&& c) : m_control(std::move(c)) {}
    bool IsAlive() const noexcept override { return m_control.IsValid(); }
};
struct InternalEditHandle : InternalHandleBase {
    winpp::ui::edit m_control;
    explicit InternalEditHandle(winpp::ui::edit&& c) : m_control(std::move(c)) {}
    bool IsAlive() const noexcept override { return m_control.IsValid(); }
};
struct InternalListBoxHandle : InternalHandleBase {
    winpp::ui::ListBox m_control;
    explicit InternalListBoxHandle(winpp::ui::ListBox&& c) : m_control(std::move(c)) {}
    bool IsAlive() const noexcept override { return m_control.IsValid(); }
};
}  // namespace detail

namespace ui {

inline control::control(control&& other) noexcept : m_hWnd(other.m_hWnd) {
    other.m_hWnd = nullptr;
}

inline control& control::operator=(control&& other) noexcept {
    if (this != &other) {
        destroy();
        m_hWnd = other.m_hWnd;
        other.m_hWnd = nullptr;
    }
    return *this;
}

inline control::~control() {
    destroy();
}

inline void control::destroy() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) {
        ::DestroyWindow(m_hWnd);
    }
    m_hWnd = nullptr;
}

inline bool control::IsValid() const noexcept {
    return m_hWnd != nullptr && ::IsWindow(m_hWnd) != 0;
}

inline void control::SetText(StringView text) {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return;
    const winpp::WideString w(text);
    ::SetWindowTextW(m_hWnd, w.c_str());
}

inline String control::GetText() const {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return String();
    const int len = ::GetWindowTextLengthW(m_hWnd);
    if (len <= 0) return String();

    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    const int got = ::GetWindowTextW(m_hWnd, &buf[0], len + 1);
    if (got <= 0) return String();
    buf.resize(static_cast<std::size_t>(got));
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

inline void control::SetEnabled(bool on) {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::EnableWindow(m_hWnd, on ? TRUE : FALSE);
}

inline void control::show(int cmd) {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::ShowWindow(m_hWnd, cmd);
}

inline void control::hide() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::ShowWindow(m_hWnd, SW_HIDE);
}

inline result<handle> button::create(const handle& parent, StringView text, int id,
                                     int x, int y, int w, int h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> pw =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(parent, winpp::HandleKind::window);
    if (!pw) return winpp::error(6u, "button::create");
    const HWND parentHwnd = pw->m_window.GetNative();

    const winpp::WideString wtext(text);
    const HWND hwnd = ::CreateWindowExW(
        0, L"BUTTON", wtext.c_str(),
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, w, h, parentHwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(button)");

    button b;
    b.m_hWnd = hwnd;
    return winpp::detail::makeHandle<winpp::detail::InternalButtonHandle>(
        winpp::HandleKind::button, std::move(b));
}

inline result<handle> edit::create(const handle& parent, StringView text, int id,
                                 int x, int y, int w, int h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> pw =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(parent, winpp::HandleKind::window);
    if (!pw) return winpp::error(6u, "edit::create");
    const HWND parentHwnd = pw->m_window.GetNative();

    const winpp::WideString wtext(text);
    const HWND hwnd = ::CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", wtext.c_str(),
        WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
        x, y, w, h, parentHwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(edit)");

    edit e;
    e.m_hWnd = hwnd;
    return winpp::detail::makeHandle<winpp::detail::InternalEditHandle>(
        winpp::HandleKind::edit, std::move(e));
}

inline result<handle> ListBox::create(const handle& parent, int id, int x, int y, int w, int h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> pw =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(parent, winpp::HandleKind::window);
    if (!pw) return winpp::error(6u, "ListBox::create");
    const HWND parentHwnd = pw->m_window.GetNative();

    const HWND hwnd = ::CreateWindowExW(
        WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
        x, y, w, h, parentHwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(ListBox)");

    ListBox lb;
    lb.m_hWnd = hwnd;
    return winpp::detail::makeHandle<winpp::detail::InternalListBoxHandle>(
        winpp::HandleKind::list_box, std::move(lb));
}

inline void ListBox::AddItem(StringView text) {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return;
    const winpp::WideString w(text);
    ::SendMessageW(m_hWnd, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(w.c_str()));
}

inline int ListBox::GetCount() const {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return 0;
    return static_cast<int>(::SendMessageW(m_hWnd, LB_GETCOUNT, 0, 0));
}

inline String ListBox::GetItem(int index) const {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return String();
    const LRESULT len = ::SendMessageW(m_hWnd, LB_GETTEXTLEN,
                                       static_cast<WPARAM>(index), 0);
    if (len <= 0) return String();

    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    ::SendMessageW(m_hWnd, LB_GETTEXT, static_cast<WPARAM>(index),
                   reinterpret_cast<LPARAM>(&buf[0]));
    buf.resize(static_cast<std::size_t>(len));
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

inline int ListBox::GetSelection() const {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return -1;
    return static_cast<int>(::SendMessageW(m_hWnd, LB_GETCURSEL, 0, 0));
}

inline void ListBox::SetSelection(int index) {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) {
        ::SendMessageW(m_hWnd, LB_SETCURSEL, static_cast<WPARAM>(index), 0);
    }
}

}  // namespace ui
}  // namespace winpp
