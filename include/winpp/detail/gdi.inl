// 唯一实现源：GDI（全部 inline，三形态共用）
#include <winpp/gdi/dc.hpp>
#include <winpp/gdi/objects.hpp>
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

namespace winpp {
namespace gdi {

// ---------------------------------------------------------------
// DeviceContext
// ---------------------------------------------------------------
inline DeviceContext::DeviceContext(DeviceContext&& other) noexcept
    : m_hDc(other.m_hDc), m_hOwner(other.m_hOwner), m_bOwns(other.m_bOwns) {
    other.m_hDc = nullptr;
    other.m_hOwner = nullptr;
    other.m_bOwns = false;
}

inline DeviceContext& DeviceContext::operator=(DeviceContext&& other) noexcept {
    if (this != &other) {
        release();
        m_hDc = other.m_hDc;
        m_hOwner = other.m_hOwner;
        m_bOwns = other.m_bOwns;
        other.m_hDc = nullptr;
        other.m_hOwner = nullptr;
        other.m_bOwns = false;
    }
    return *this;
}

inline DeviceContext::~DeviceContext() {
    release();
}

inline void DeviceContext::release() noexcept {
    if (m_hDc == nullptr) return;
    if (m_bOwns) {
        if (m_hOwner != nullptr) {
            ::ReleaseDC(m_hOwner, m_hDc);
        } else {
            ::DeleteDC(m_hDc);
        }
    }
    m_hDc = nullptr;
    m_hOwner = nullptr;
    m_bOwns = false;
}

inline DeviceContext DeviceContext::borrow(HDC h) noexcept {
    DeviceContext d;
    d.m_hDc = h;
    d.m_bOwns = false;
    return d;
}

inline result<DeviceContext> DeviceContext::FromWindow(HWND hwnd) {
    const HDC h = ::GetDC(hwnd);
    if (h == nullptr) return winpp::CaptureLastError("GetDC");

    DeviceContext d;
    d.m_hDc = h;
    d.m_hOwner = hwnd;
    d.m_bOwns = true;
    return d;
}

inline result<DeviceContext> DeviceContext::CreateCompatible(HDC src) {
    const HDC h = ::CreateCompatibleDC(src);
    if (h == nullptr) return winpp::CaptureLastError("CreateCompatibleDC");

    DeviceContext d;
    d.m_hDc = h;
    d.m_bOwns = true;
    return d;
}

inline void DeviceContext::FillRect(const RECT& rc, HBRUSH brush) noexcept {
    if (m_hDc != nullptr) ::FillRect(m_hDc, &rc, brush);
}

inline void DeviceContext::TextOut(int x, int y, StringView GetText) {
    if (m_hDc == nullptr) return;
    const winpp::WideString w(GetText);
    ::TextOutW(m_hDc, x, y, w.c_str(), static_cast<int>(w.str().size()));
}

inline void DeviceContext::TextRect(const RECT& rc, StringView GetText, unsigned format) {
    if (m_hDc == nullptr) return;
    const winpp::WideString w(GetText);
    RECT r = rc;
    ::DrawTextW(m_hDc, w.c_str(), static_cast<int>(w.str().size()), &r, format);
}

inline void DeviceContext::SetTextColor(COLORREF color) noexcept {
    if (m_hDc != nullptr) ::SetTextColor(m_hDc, color);
}

inline void DeviceContext::SetBkMode(int mode) noexcept {
    if (m_hDc != nullptr) ::SetBkMode(m_hDc, mode);
}

inline void DeviceContext::SetBkColor(COLORREF color) noexcept {
    if (m_hDc != nullptr) ::SetBkColor(m_hDc, color);
}

inline void DeviceContext::DrawRectangle(const RECT& rc) noexcept {
    if (m_hDc != nullptr) ::Rectangle(m_hDc, rc.left, rc.top, rc.right, rc.bottom);
}

inline void DeviceContext::DrawLine(int x1, int y1, int x2, int y2) noexcept {
    if (m_hDc == nullptr) return;
    ::MoveToEx(m_hDc, x1, y1, nullptr);
    ::LineTo(m_hDc, x2, y2);
}

inline void DeviceContext::DrawEllipse(const RECT& rc) noexcept {
    if (m_hDc != nullptr) ::Ellipse(m_hDc, rc.left, rc.top, rc.right, rc.bottom);
}

// ---------------------------------------------------------------
// BackBuffer
// ---------------------------------------------------------------
inline BackBuffer::BackBuffer() noexcept
    : m_hMemDc(nullptr), m_hBitmap(nullptr), m_hOldBitmap(nullptr),
      m_hTarget(nullptr), m_nWidth(0), m_nHeight(0) {}

inline BackBuffer::BackBuffer(BackBuffer&& other) noexcept
    : m_hMemDc(other.m_hMemDc), m_hBitmap(other.m_hBitmap), m_hOldBitmap(other.m_hOldBitmap),
      m_hTarget(other.m_hTarget), m_nWidth(other.m_nWidth), m_nHeight(other.m_nHeight) {
    other.m_hMemDc = nullptr;
    other.m_hBitmap = nullptr;
    other.m_hOldBitmap = nullptr;
    other.m_hTarget = nullptr;
    other.m_nWidth = 0;
    other.m_nHeight = 0;
}

inline BackBuffer& BackBuffer::operator=(BackBuffer&& other) noexcept {
    if (this != &other) {
        destroy();
        m_hMemDc = other.m_hMemDc;
        m_hBitmap = other.m_hBitmap;
        m_hOldBitmap = other.m_hOldBitmap;
        m_hTarget = other.m_hTarget;
        m_nWidth = other.m_nWidth;
        m_nHeight = other.m_nHeight;
        other.m_hMemDc = nullptr;
        other.m_hBitmap = nullptr;
        other.m_hOldBitmap = nullptr;
        other.m_hTarget = nullptr;
        other.m_nWidth = 0;
        other.m_nHeight = 0;
    }
    return *this;
}

inline BackBuffer::~BackBuffer() {
    destroy();
}

inline void BackBuffer::destroy() noexcept {
    if (m_hMemDc != nullptr) {
        if (m_hOldBitmap != nullptr) ::SelectObject(m_hMemDc, m_hOldBitmap);
        ::DeleteDC(m_hMemDc);
    }
    if (m_hBitmap != nullptr) ::DeleteObject(m_hBitmap);
    m_hMemDc = nullptr;
    m_hBitmap = nullptr;
    m_hOldBitmap = nullptr;
    m_hTarget = nullptr;
    m_nWidth = 0;
    m_nHeight = 0;
}

inline result<BackBuffer> BackBuffer::create(HDC target, int width, int height) {
    if (target == nullptr || width <= 0 || height <= 0) {
        return winpp::error(87u, "BackBuffer::create");  // ERROR_INVALID_PARAMETER
    }

    const HDC mem = ::CreateCompatibleDC(target);
    if (mem == nullptr) return winpp::CaptureLastError("CreateCompatibleDC");

    const HBITMAP bmp = ::CreateCompatibleBitmap(target, width, height);
    if (bmp == nullptr) {
        ::DeleteDC(mem);
        return winpp::CaptureLastError("CreateCompatibleBitmap");
    }

    const HGDIOBJ GetOld = ::SelectObject(mem, bmp);

    BackBuffer bb;
    bb.m_hMemDc = mem;
    bb.m_hBitmap = bmp;
    bb.m_hOldBitmap = GetOld;
    bb.m_hTarget = target;
    bb.m_nWidth = width;
    bb.m_nHeight = height;
    return bb;
}

inline void BackBuffer::flush(int x, int y) noexcept {
    if (m_hMemDc == nullptr || m_hTarget == nullptr) return;
    ::BitBlt(m_hTarget, x, y, m_nWidth, m_nHeight, m_hMemDc, 0, 0, SRCCOPY);
}

// ---------------------------------------------------------------
// GDI 对象工厂
// ---------------------------------------------------------------
inline result<pen> MakePen(COLORREF color, int width, int style) {
    const HPEN h = ::CreatePen(style, width, color);
    if (h == nullptr) return winpp::CaptureLastError("CreatePen");
    return pen(h);
}

inline result<brush> MakeSolidBrush(COLORREF color) {
    const HBRUSH h = ::CreateSolidBrush(color);
    if (h == nullptr) return winpp::CaptureLastError("CreateSolidBrush");
    return brush(h);
}

inline result<font> MakeFont(StringView face, int height, int weight) {
    const winpp::WideString wface(face);
    const HFONT h = ::CreateFontW(
        height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, wface.c_str());
    if (h == nullptr) return winpp::CaptureLastError("CreateFontW");
    return font(h);
}

}  // namespace gdi
}  // namespace winpp
