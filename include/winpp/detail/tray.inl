// 唯一实现源：托盘图标（全部 inline）
#include <winpp/ui/tray.hpp>

namespace winpp {
namespace ui {

inline TrayIcon::TrayIcon() noexcept : m_bAdded(false) {
    ::ZeroMemory(&m_nid, sizeof(m_nid));
    m_nid.cbSize = sizeof(m_nid);
}

inline TrayIcon::~TrayIcon() {
    Remove();
}

inline Result<void> TrayIcon::add(HWND owner, unsigned int id, StringView tooltip, HICON icon) {
    if (m_bAdded) Remove();

    ::ZeroMemory(&m_nid, sizeof(m_nid));
    m_nid.cbSize = sizeof(m_nid);
    m_nid.hWnd = owner;
    m_nid.uID = id;
    m_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    m_nid.uCallbackMessage = WM_APP + 1;
    m_nid.hIcon = (icon != nullptr) ? icon : ::LoadIconW(nullptr, MAKEINTRESOURCEW(32512));  // IDI_APPLICATION

    const winpp::WideString wtip(tooltip);
    ::lstrcpynW(m_nid.szTip, wtip.c_str(), 128);

    if (!::Shell_NotifyIconW(NIM_ADD, &m_nid)) {
        return winpp::CaptureLastError("Shell_NotifyIconW(NIM_ADD)");
    }
    m_bAdded = true;
    return Result<void>();
}

inline void TrayIcon::Remove() {
    if (!m_bAdded) return;
    ::Shell_NotifyIconW(NIM_DELETE, &m_nid);
    m_bAdded = false;
}

inline void TrayIcon::SetTooltip(StringView tooltip) {
    if (!m_bAdded) return;
    const winpp::WideString wtip(tooltip);
    ::lstrcpynW(m_nid.szTip, wtip.c_str(), 128);
    m_nid.uFlags = NIF_TIP;
    ::Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

}  // namespace ui
}  // namespace winpp
