// WinAPI++ 托盘图标
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

namespace winpp {
namespace ui {

class TrayIcon {
public:
    TrayIcon() noexcept;
    ~TrayIcon();

    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    // 创建托盘图标句柄（HandleKind::tray_icon）。owner 为窗口 Handle。
    WINPP_NODISCARD static result<handle> create(const handle& owner, unsigned int id,
                                                 StringView tooltip, HICON icon = nullptr);

    // 添加托盘图标。owner 接收 uCallbackMessage（WM_APP + 1）。（内部实现）
    result<void> add(HWND owner, unsigned int id, StringView tooltip, HICON icon = nullptr);

    void remove();
    void SetTooltip(StringView tooltip);

    bool IsAdded() const noexcept { return m_bAdded; }

private:
    NOTIFYICONDATAW m_nid;
    bool            m_bAdded;
};

// ---- 托盘图标句柄操作（自由函数；第一参数为 HandleKind::tray_icon 的 handle）----
WINPP_NODISCARD result<void> RemoveTrayIcon(const handle& h);
WINPP_NODISCARD result<void> SetTrayTooltip(const handle& h, StringView tooltip);
WINPP_NODISCARD bool IsTrayIconAdded(const handle& h) noexcept;

}  // namespace ui
}  // namespace winpp

#include <winpp/detail/tray.inl>
