// WinAPI++ GDI 设备上下文
//
// 设计要点：
//   - 窗口 DC 与内存 DC 统一由 DeviceContext 管理，析构时按来源释放。
//   - 对外工厂返回统一 Handle（HandleKind::device_context / back_buffer）。
//   - 绘制操作由 gdi 命名空间自由函数接收 Handle。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

namespace winpp {
namespace gdi {

// 内部 DC 实现类；对外请使用 Handle 与 gdi 命名空间自由函数。
class DeviceContext {
public:
    DeviceContext() noexcept : m_hDc(nullptr), m_hOwner(nullptr), m_bOwns(false) {}
    explicit DeviceContext(HDC h) noexcept : m_hDc(h), m_hOwner(nullptr), m_bOwns(false) {}

    DeviceContext(DeviceContext&& other) noexcept;
    DeviceContext& operator=(DeviceContext&& other) noexcept;
    DeviceContext(const DeviceContext&) = delete;
    DeviceContext& operator=(const DeviceContext&) = delete;
    ~DeviceContext();

    bool IsValid() const noexcept { return m_hDc != nullptr; }
    HDC  GetNative() const noexcept { return m_hDc; }

    // 借用外部 DC（如 BeginPaint 拿到的），析构不释放。返回统一句柄。
    WINPP_NODISCARD static result<handle> borrow(HDC h);

    // 窗口 DC（GetDC / ReleaseDC）；hwnd 传 nullptr 表示屏幕 DC。返回统一句柄。
    WINPP_NODISCARD static result<handle> FromWindow(HWND hwnd);

    // 内存 DC（CreateCompatibleDC / DeleteDC）。返回统一句柄。
    WINPP_NODISCARD static result<handle> CreateCompatible(HDC src);

    void release() noexcept;

    // ---- 内部绘制成员（对外统一走 gdi 自由函数）----
    // 返回 Win32 调用是否成功；失败时返回带 GetLastError() 的错误。
    result<void> FillRect(const RECT& rc, HBRUSH brush);
    result<void> TextOut(int x, int y, StringView text);
    result<void> TextRect(const RECT& rc, StringView text, unsigned format = DT_LEFT);
    result<void> SetTextColor(COLORREF color);
    result<void> SetBkMode(int mode);
    result<void> SetBkColor(COLORREF color);
    result<void> DrawRectangle(const RECT& rc);
    result<void> DrawLine(int x1, int y1, int x2, int y2);
    result<void> DrawEllipse(const RECT& rc);

private:
    HDC  m_hDc;
    HWND m_hOwner;
    bool m_bOwns;
};

// 双缓冲：先画到内存位图，再一次性贴回目标 DC
class BackBuffer {
public:
    BackBuffer() noexcept;
    BackBuffer(BackBuffer&& other) noexcept;
    BackBuffer& operator=(BackBuffer&& other) noexcept;
    BackBuffer(const BackBuffer&) = delete;
    BackBuffer& operator=(const BackBuffer&) = delete;
    ~BackBuffer();

    // 返回统一句柄（HandleKind::back_buffer）。
    // raw HDC 版不延长目标 DC 生命周期；Handle 版会把目标 DC 的 handle 保存在
    // BackBuffer 内部，直到 BackBuffer 释放才释放该引用。
    WINPP_NODISCARD static result<handle> create(HDC target, int width, int height);
    WINPP_NODISCARD static result<handle> create(const handle& targetDc, int width, int height);

    bool IsValid() const noexcept { return m_hMemDc != nullptr; }
    HDC  GetNative() const noexcept { return m_hMemDc; }

    WINPP_NODISCARD result<void> flush(int x = 0, int y = 0);

private:
    void destroy() noexcept;

    HDC     m_hMemDc;
    HBITMAP m_hBitmap;
    HGDIOBJ m_hOldBitmap;
    HDC     m_hTarget;
    int     m_nWidth;
    int     m_nHeight;
    winpp::handle m_targetDc;   // 可选：延长目标 DC 生命周期（Handle 重载）
};

// ---- GDI 句柄操作（第一参数为 HandleKind::device_context 的 handle）----
WINPP_NODISCARD result<void> FillRect(const handle& dc, const RECT& rc, const handle& brush);
WINPP_NODISCARD result<void> TextOut(const handle& dc, int x, int y, StringView text);
WINPP_NODISCARD result<void> TextRect(const handle& dc, const RECT& rc, StringView text,
                                      unsigned format = DT_LEFT);
WINPP_NODISCARD result<void> SetTextColor(const handle& dc, COLORREF color);
WINPP_NODISCARD result<void> SetBkMode(const handle& dc, int mode);
WINPP_NODISCARD result<void> SetBkColor(const handle& dc, COLORREF color);
WINPP_NODISCARD result<void> DrawRectangle(const handle& dc, const RECT& rc);
WINPP_NODISCARD result<void> DrawLine(const handle& dc, int x1, int y1, int x2, int y2);
WINPP_NODISCARD result<void> DrawEllipse(const handle& dc, const RECT& rc);

// 双缓冲句柄操作（HandleKind::back_buffer）
WINPP_NODISCARD result<void> flush(const handle& backBuffer, int x = 0, int y = 0);

// 取 DC 原生句柄（device_context 或 back_buffer 均可）
WINPP_NODISCARD result<HDC> GetDc(const handle& h);

}  // namespace gdi
}  // namespace winpp

#include <winpp/detail/gdi.inl>
