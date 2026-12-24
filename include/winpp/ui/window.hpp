// WinAPI++ 窗口与消息循环
//
// 设计要点（见 Plan0 §6.5）：
//   - WndProc 用 GWLP_USERDATA 绑定内部 window 对象，未注册的消息走 DefWindowProcW。
//   - 消息处理器用运行时 unordered_map 注册；回调第一个参数为窗口 Handle。
//   - 对外工厂返回统一 Handle（HandleKind::window），业务操作由 ui 命名空间自由函数完成。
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

#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>

namespace winpp {
namespace ui {

struct WindowOptions {
    StringView   title;
    int           width  = 800;
    int           height = 600;
    unsigned long style  = WS_OVERLAPPEDWINDOW;
    bool          center = true;
};

// 消息处理器：第一个参数是窗口 Handle（HandleKind::window）。
typedef std::function<LRESULT(winpp::handle, UINT, WPARAM, LPARAM)> handler;

// 内部窗口实现类；对外请使用 window::create() 返回的 Handle 与 ui 命名空间自由函数。
class window {
public:
    typedef ::winpp::ui::handler handler;

    window() noexcept : m_hWnd(nullptr), m_selfHandleID(0) {}
    window(window&& other) noexcept;
    window& operator=(window&& other) noexcept;
    window(const window&) = delete;
    window& operator=(const window&) = delete;
    ~window();

    // 创建窗口，返回统一句柄（HandleKind::window）。
    WINPP_NODISCARD static result<handle> create(const WindowOptions& opts);

    bool IsValid() const noexcept;
    HWND GetNative() const noexcept { return m_hWnd; }

    void show(int cmd = SW_SHOW) noexcept;
    void hide() noexcept;
    void close() noexcept;
    void SetTitle(StringView title);

    // 注册 / 注销某条消息的处理器
    void on(UINT msg, handler h);
    void off(UINT msg);

    // 局部消息循环，直到收到 WM_QUIT
    int run();

private:
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT dispatch(UINT msg, WPARAM wp, LPARAM lp);

    HWND m_hWnd;
    unsigned long long m_selfHandleID;
    std::unordered_map<UINT, handler> m_mapHandlers;
    mutable std::mutex m_mtx;   // 保护 m_mapHandlers（回调执行期间不持锁）
};

// 全局消息循环（不需要绑定某个窗口时使用）
int MessageLoop();

}  // namespace ui
}  // namespace winpp

// GUI 层实现全部内联，无条件包含
#include <winpp/detail/window.inl>
