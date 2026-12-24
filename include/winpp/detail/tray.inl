// 唯一实现源：托盘图标（全部 inline）
#include <winpp/ui/tray.hpp>
#include <winpp/ui/window.hpp>

#include <memory>

namespace winpp {
namespace detail {
struct InternalTrayIconHandle : InternalHandleBase {
    winpp::ui::TrayIcon m_tray;
};
}  // namespace detail

namespace ui {

inline TrayIcon::TrayIcon() noexcept : m_bAdded(false) {
    ::ZeroMemory(&m_nid, sizeof(m_nid));
    m_nid.cbSize = sizeof(m_nid);
}

inline TrayIcon::~TrayIcon() {
    remove();
}

inline result<handle> TrayIcon::create(const handle& owner, unsigned int id,
                                        StringView tooltip, HICON icon) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> pw =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(owner, winpp::HandleKind::window);
    if (!pw) return winpp::error(6u, "TrayIcon::create");
    const HWND ownerHwnd = pw->m_window.GetNative();

    winpp::detail::InternalTrayIconHandle* raw = new winpp::detail::InternalTrayIconHandle();
    result<void> r = raw->m_tray.add(ownerHwnd, id, tooltip, icon);
    if (!r) {
        delete raw;
        return r.error();
    }
    return winpp::detail::makeHandleOwned<winpp::detail::InternalTrayIconHandle>(
        winpp::HandleKind::tray_icon, raw);
}

inline result<void> TrayIcon::add(HWND owner, unsigned int id, StringView tooltip, HICON icon) {
    if (m_bAdded) remove();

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
    return result<void>();
}

inline void TrayIcon::remove() {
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

inline result<void> RemoveTrayIcon(const handle& h) {
    std::shared_ptr<winpp::detail::InternalTrayIconHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTrayIconHandle>(h, winpp::HandleKind::tray_icon);
    if (!p) return winpp::error(6u, "ui::RemoveTrayIcon");
    p->m_tray.remove();
    return result<void>();
}

inline result<void> SetTrayTooltip(const handle& h, StringView tooltip) {
    std::shared_ptr<winpp::detail::InternalTrayIconHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTrayIconHandle>(h, winpp::HandleKind::tray_icon);
    if (!p) return winpp::error(6u, "ui::SetTrayTooltip");
    p->m_tray.SetTooltip(tooltip);
    return result<void>();
}

inline bool IsTrayIconAdded(const handle& h) noexcept {
    std::shared_ptr<winpp::detail::InternalTrayIconHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTrayIconHandle>(h, winpp::HandleKind::tray_icon);
    return p && p->m_tray.IsAdded();
}

}  // namespace ui
}  // namespace winpp
