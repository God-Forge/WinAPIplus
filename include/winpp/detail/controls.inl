// 唯一实现源：控件（全部 inline）
#include <winpp/ui/controls.hpp>

namespace winpp {
namespace ui {

inline Control::Control(Control&& other) noexcept : m_hWnd(other.m_hWnd) {
    other.m_hWnd = nullptr;
}

inline Control& Control::operator=(Control&& other) noexcept {
    if (this != &other) {
        destroy();
        m_hWnd = other.m_hWnd;
        other.m_hWnd = nullptr;
    }
    return *this;
}

inline Control::~Control() {
    destroy();
}

inline void Control::destroy() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) {
        ::DestroyWindow(m_hWnd);
    }
    m_hWnd = nullptr;
}

inline bool Control::IsValid() const noexcept {
    return m_hWnd != nullptr && ::IsWindow(m_hWnd) != 0;
}

inline void Control::SetText(StringView GetText) {
    if (m_hWnd == nullptr) return;
    const winpp::WideString w(GetText);
    ::SetWindowTextW(m_hWnd, w.c_str());
}

inline std::string Control::GetText() const {
    if (m_hWnd == nullptr) return std::string();
    const int len = ::GetWindowTextLengthW(m_hWnd);
    if (len <= 0) return std::string();

    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    const int got = ::GetWindowTextW(m_hWnd, &buf[0], len + 1);
    if (got <= 0) return std::string();
    buf.resize(static_cast<std::size_t>(got));
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

inline void Control::SetEnabled(bool On) {
    if (m_hWnd != nullptr) ::EnableWindow(m_hWnd, On ? TRUE : FALSE);
}

inline void Control::Show(int cmd) {
    if (m_hWnd != nullptr) ::ShowWindow(m_hWnd, cmd);
}

inline void Control::Hide() noexcept {
    if (m_hWnd != nullptr) ::ShowWindow(m_hWnd, SW_HIDE);
}

inline Result<Button> Button::Create(HWND parent, StringView GetText, int id,
                                     int x, int y, int w, int h) {
    const winpp::WideString wtext(GetText);
    const HWND hwnd = ::CreateWindowExW(
        0, L"BUTTON", wtext.c_str(),
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, w, h, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(Button)");

    Button b;
    b.m_hWnd = hwnd;
    return b;
}

inline Result<Edit> Edit::Create(HWND parent, StringView GetText, int id,
                                 int x, int y, int w, int h) {
    const winpp::WideString wtext(GetText);
    const HWND hwnd = ::CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", wtext.c_str(),
        WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
        x, y, w, h, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(Edit)");

    Edit e;
    e.m_hWnd = hwnd;
    return e;
}

inline Result<ListBox> ListBox::Create(HWND parent, int id, int x, int y, int w, int h) {
    const HWND hwnd = ::CreateWindowExW(
        WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
        x, y, w, h, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(ListBox)");

    ListBox lb;
    lb.m_hWnd = hwnd;
    return lb;
}

inline void ListBox::AddItem(StringView GetText) {
    if (m_hWnd == nullptr) return;
    const winpp::WideString w(GetText);
    ::SendMessageW(m_hWnd, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(w.c_str()));
}

inline int ListBox::GetCount() const {
    if (m_hWnd == nullptr) return 0;
    return static_cast<int>(::SendMessageW(m_hWnd, LB_GETCOUNT, 0, 0));
}

inline std::string ListBox::GetItem(int index) const {
    if (m_hWnd == nullptr) return std::string();
    const LRESULT len = ::SendMessageW(m_hWnd, LB_GETTEXTLEN,
                                       static_cast<WPARAM>(index), 0);
    if (len <= 0) return std::string();

    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    ::SendMessageW(m_hWnd, LB_GETTEXT, static_cast<WPARAM>(index),
                   reinterpret_cast<LPARAM>(&buf[0]));
    buf.resize(static_cast<std::size_t>(len));
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

inline int ListBox::GetSelection() const {
    if (m_hWnd == nullptr) return -1;
    return static_cast<int>(::SendMessageW(m_hWnd, LB_GETCURSEL, 0, 0));
}

inline void ListBox::SetSelection(int index) {
    if (m_hWnd != nullptr) {
        ::SendMessageW(m_hWnd, LB_SETCURSEL, static_cast<WPARAM>(index), 0);
    }
}

}  // namespace ui
}  // namespace winpp
