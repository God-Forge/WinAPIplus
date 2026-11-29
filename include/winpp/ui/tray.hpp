// WinAPI++ 托盘图标
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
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

    // 添加托盘图标。owner 接收 uCallbackMessage（WM_APP + 1）。
    Result<void> add(HWND owner, unsigned int id, StringView tooltip, HICON icon = nullptr);

    void Remove();
    void SetTooltip(StringView tooltip);

    bool IsAdded() const noexcept { return m_bAdded; }

private:
    NOTIFYICONDATAW m_nid;
    bool            m_bAdded;
};

}  // namespace ui
}  // namespace winpp

#include <winpp/detail/tray.inl>
