// WinAPI++ GDI 设备上下文
//
// 设计要点：
//   - 窗口 DC 与内存 DC 统一由 DeviceContext 管理，析构时按来源释放。
//   - BackBuffer 提供双缓冲，避免重绘闪烁。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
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

    // 借用外部 DC（如 BeginPaint 拿到的），析构不释放
    static DeviceContext borrow(HDC h) noexcept;

    // 窗口 DC（GetDC / ReleaseDC）；hwnd 传 nullptr 表示屏幕 DC
    static result<DeviceContext> FromWindow(HWND hwnd);

    // 内存 DC（CreateCompatibleDC / DeleteDC）
    static result<DeviceContext> CreateCompatible(HDC src);

    void release() noexcept;

    // ---- 绘制 ----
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

    static result<BackBuffer> create(HDC target, int width, int height);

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

}  // namespace gdi
}  // namespace winpp

#include <winpp/detail/gdi.inl>
