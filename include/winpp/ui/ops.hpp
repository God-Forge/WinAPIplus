// WinAPI++ 界面层 Handle 操作（窗口 / 控件 / DPI）
//
// 所有函数都通过第一个 handle 参数定位内部表项并核对 Handle.kind。
#pragma once

#include <winpp/ui/window.hpp>
#include <winpp/ui/controls.hpp>
#include <winpp/ui/dpi.hpp>

namespace winpp {
namespace ui {

// ---- 窗口 Handle（HandleKind::window）；show/hide/GetNative 也接受控件 ----
WINPP_NODISCARD result<void> show(const handle& h, int cmd = SW_SHOW);
WINPP_NODISCARD result<void> hide(const handle& h);
WINPP_NODISCARD result<void> close(const handle& h);
WINPP_NODISCARD result<void> SetTitle(const handle& h, StringView title);
WINPP_NODISCARD result<void> on(const handle& h, UINT msg, handler fn);
WINPP_NODISCARD result<void> off(const handle& h, UINT msg);
WINPP_NODISCARD result<int> run(const handle& h);
WINPP_NODISCARD result<HWND> GetNative(const handle& h);

// ---- 控件 Handle（HandleKind::button / edit / list_box）----
WINPP_NODISCARD result<void> SetText(const handle& h, StringView GetText);
WINPP_NODISCARD result<std::string> GetText(const handle& h);
WINPP_NODISCARD result<void> SetEnabled(const handle& h, bool on);

// ---- ListBox Handle（HandleKind::list_box）----
WINPP_NODISCARD result<void> AddItem(const handle& h, StringView GetText);
WINPP_NODISCARD result<int> GetCount(const handle& h);
WINPP_NODISCARD result<std::string> GetItem(const handle& h, int index);
WINPP_NODISCARD result<int> GetSelection(const handle& h);
WINPP_NODISCARD result<void> SetSelection(const handle& h, int index);

// ---- DPI（窗口 Handle 重载）----
WINPP_NODISCARD result<unsigned int> GetWindowDpi(const handle& h);

}  // namespace ui
}  // namespace winpp

#include <winpp/detail/ui_ops.inl>
