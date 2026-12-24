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
    void FillRect(const RECT& rc, HBRUSH brush) noexcept;
    void TextOut(int x, int y, StringView GetText);
    void TextRect(const RECT& rc, StringView GetText, unsigned format = DT_LEFT);
    void SetTextColor(COLORREF color) noexcept;
    void SetBkMode(int mode) noexcept;
    void SetBkColor(COLORREF color) noexcept;
    void DrawRectangle(const RECT& rc) noexcept;
    void DrawLine(int x1, int y1, int x2, int y2) noexcept;
    void DrawEllipse(const RECT& rc) noexcept;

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
    WINPP_NODISCARD static result<handle> create(HDC target, int width, int height);

    bool IsValid() const noexcept { return m_hMemDc != nullptr; }
    HDC  GetNative() const noexcept { return m_hMemDc; }

    void flush(int x = 0, int y = 0) noexcept;

private:
    void destroy() noexcept;

    HDC     m_hMemDc;
    HBITMAP m_hBitmap;
    HGDIOBJ m_hOldBitmap;
    HDC     m_hTarget;
    int     m_nWidth;
    int     m_nHeight;
};

// ---- GDI 句柄操作（第一参数为 HandleKind::device_context 的 handle）----
WINPP_NODISCARD result<void> FillRect(const handle& dc, const RECT& rc, const handle& brush);
WINPP_NODISCARD result<void> TextOut(const handle& dc, int x, int y, StringView GetText);
WINPP_NODISCARD result<void> TextRect(const handle& dc, const RECT& rc, StringView GetText,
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
