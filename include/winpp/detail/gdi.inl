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

#include <memory>
#include <utility>

namespace winpp {
namespace detail {

struct InternalDcHandle : InternalHandleBase {
    winpp::gdi::DeviceContext m_ctx;
    explicit InternalDcHandle(winpp::gdi::DeviceContext&& d) : m_ctx(std::move(d)) {}
};
struct InternalBackBufferHandle : InternalHandleBase {
    winpp::gdi::BackBuffer m_bb;
    explicit InternalBackBufferHandle(winpp::gdi::BackBuffer&& b) : m_bb(std::move(b)) {}
};
struct InternalPenHandle : InternalHandleBase {
    winpp::gdi::pen m_pen;
    explicit InternalPenHandle(winpp::gdi::pen&& p) : m_pen(std::move(p)) {}
};
struct InternalBrushHandle : InternalHandleBase {
    winpp::gdi::brush m_brush;
    explicit InternalBrushHandle(winpp::gdi::brush&& b) : m_brush(std::move(b)) {}
};
struct InternalFontHandle : InternalHandleBase {
    winpp::gdi::font m_font;
    explicit InternalFontHandle(winpp::gdi::font&& f) : m_font(std::move(f)) {}
};

}  // namespace detail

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

inline result<handle> DeviceContext::borrow(HDC h) {
    if (h == nullptr) return winpp::error(87u, "DeviceContext::borrow");
    DeviceContext d;
    d.m_hDc = h;
    d.m_bOwns = false;
    return winpp::detail::makeHandle<winpp::detail::InternalDcHandle>(
        winpp::HandleKind::device_context, std::move(d));
}

inline result<handle> DeviceContext::FromWindow(HWND hwnd) {
    const HDC h = ::GetDC(hwnd);
    if (h == nullptr) return winpp::CaptureLastError("GetDC");

    DeviceContext d;
    d.m_hDc = h;
    d.m_hOwner = hwnd;
    d.m_bOwns = true;
    return winpp::detail::makeHandle<winpp::detail::InternalDcHandle>(
        winpp::HandleKind::device_context, std::move(d));
}

inline result<handle> DeviceContext::CreateCompatible(HDC src) {
    const HDC h = ::CreateCompatibleDC(src);
    if (h == nullptr) return winpp::CaptureLastError("CreateCompatibleDC");

    DeviceContext d;
    d.m_hDc = h;
    d.m_bOwns = true;
    return winpp::detail::makeHandle<winpp::detail::InternalDcHandle>(
        winpp::HandleKind::device_context, std::move(d));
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

inline result<handle> BackBuffer::create(HDC target, int width, int height) {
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
    return winpp::detail::makeHandle<winpp::detail::InternalBackBufferHandle>(
        winpp::HandleKind::back_buffer, std::move(bb));
}

inline void BackBuffer::flush(int x, int y) noexcept {
    if (m_hMemDc == nullptr || m_hTarget == nullptr) return;
    ::BitBlt(m_hTarget, x, y, m_nWidth, m_nHeight, m_hMemDc, 0, 0, SRCCOPY);
}

// ---------------------------------------------------------------
// GDI 对象工厂
// ---------------------------------------------------------------
inline result<handle> MakePen(COLORREF color, int width, int style) {
    const HPEN h = ::CreatePen(style, width, color);
    if (h == nullptr) return winpp::CaptureLastError("CreatePen");
    return winpp::detail::makeHandle<winpp::detail::InternalPenHandle>(
        winpp::HandleKind::pen, pen(h));
}

inline result<handle> MakeSolidBrush(COLORREF color) {
    const HBRUSH h = ::CreateSolidBrush(color);
    if (h == nullptr) return winpp::CaptureLastError("CreateSolidBrush");
    return winpp::detail::makeHandle<winpp::detail::InternalBrushHandle>(
        winpp::HandleKind::brush, brush(h));
}

inline result<handle> MakeFont(StringView face, int height, int weight) {
    const winpp::WideString wface(face);
    const HFONT h = ::CreateFontW(
        height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, wface.c_str());
    if (h == nullptr) return winpp::CaptureLastError("CreateFontW");
    return winpp::detail::makeHandle<winpp::detail::InternalFontHandle>(
        winpp::HandleKind::font, font(h));
}

inline result<HGDIOBJ> GetObject(const handle& h) {
    if (h.kind == winpp::HandleKind::pen) {
        std::shared_ptr<winpp::detail::InternalPenHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalPenHandle>(h, winpp::HandleKind::pen);
        if (!p) return winpp::error(6u, "gdi::GetObject");
        return reinterpret_cast<HGDIOBJ>(p->m_pen.get());
    }
    if (h.kind == winpp::HandleKind::brush) {
        std::shared_ptr<winpp::detail::InternalBrushHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalBrushHandle>(h, winpp::HandleKind::brush);
        if (!p) return winpp::error(6u, "gdi::GetObject");
        return reinterpret_cast<HGDIOBJ>(p->m_brush.get());
    }
    if (h.kind == winpp::HandleKind::font) {
        std::shared_ptr<winpp::detail::InternalFontHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalFontHandle>(h, winpp::HandleKind::font);
        if (!p) return winpp::error(6u, "gdi::GetObject");
        return reinterpret_cast<HGDIOBJ>(p->m_font.get());
    }
    return winpp::error(6u, "gdi::GetObject");
}

inline result<HDC> GetDc(const handle& h) {
    if (h.kind == winpp::HandleKind::device_context) {
        std::shared_ptr<winpp::detail::InternalDcHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(h, winpp::HandleKind::device_context);
        if (!p) return winpp::error(6u, "gdi::GetDc");
        return p->m_ctx.GetNative();
    }
    if (h.kind == winpp::HandleKind::back_buffer) {
        std::shared_ptr<winpp::detail::InternalBackBufferHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalBackBufferHandle>(h, winpp::HandleKind::back_buffer);
        if (!p) return winpp::error(6u, "gdi::GetDc");
        return p->m_bb.GetNative();
    }
    return winpp::error(6u, "gdi::GetDc");
}

// ---------------------------------------------------------------
// Handle 绘制操作
// ---------------------------------------------------------------
#define WINPP_GDI_DC_GUARD(name) \
    std::shared_ptr<winpp::detail::InternalDcHandle> pDc = \
        winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(dc, winpp::HandleKind::device_context); \
    if (!pDc) return winpp::error(6u, name)

inline result<void> FillRect(const handle& dc, const RECT& rc, const handle& brush) {
    WINPP_GDI_DC_GUARD("gdi::FillRect");
    std::shared_ptr<winpp::detail::InternalBrushHandle> pBrush =
        winpp::detail::resolveHandle<winpp::detail::InternalBrushHandle>(brush, winpp::HandleKind::brush);
    if (!pBrush) return winpp::error(6u, "gdi::FillRect");
    pDc->m_ctx.FillRect(rc, pBrush->m_brush.get());
    return result<void>();
}

inline result<void> TextOut(const handle& dc, int x, int y, StringView GetText) {
    WINPP_GDI_DC_GUARD("gdi::TextOut");
    pDc->m_ctx.TextOut(x, y, GetText);
    return result<void>();
}

inline result<void> TextRect(const handle& dc, const RECT& rc, StringView GetText, unsigned format) {
    WINPP_GDI_DC_GUARD("gdi::TextRect");
    pDc->m_ctx.TextRect(rc, GetText, format);
    return result<void>();
}

inline result<void> SetTextColor(const handle& dc, COLORREF color) {
    WINPP_GDI_DC_GUARD("gdi::SetTextColor");
    pDc->m_ctx.SetTextColor(color);
    return result<void>();
}

inline result<void> SetBkMode(const handle& dc, int mode) {
    WINPP_GDI_DC_GUARD("gdi::SetBkMode");
    pDc->m_ctx.SetBkMode(mode);
    return result<void>();
}

inline result<void> SetBkColor(const handle& dc, COLORREF color) {
    WINPP_GDI_DC_GUARD("gdi::SetBkColor");
    pDc->m_ctx.SetBkColor(color);
    return result<void>();
}

inline result<void> DrawRectangle(const handle& dc, const RECT& rc) {
    WINPP_GDI_DC_GUARD("gdi::DrawRectangle");
    pDc->m_ctx.DrawRectangle(rc);
    return result<void>();
}

inline result<void> DrawLine(const handle& dc, int x1, int y1, int x2, int y2) {
    WINPP_GDI_DC_GUARD("gdi::DrawLine");
    pDc->m_ctx.DrawLine(x1, y1, x2, y2);
    return result<void>();
}

inline result<void> DrawEllipse(const handle& dc, const RECT& rc) {
    WINPP_GDI_DC_GUARD("gdi::DrawEllipse");
    pDc->m_ctx.DrawEllipse(rc);
    return result<void>();
}

inline result<void> flush(const handle& backBuffer, int x, int y) {
    std::shared_ptr<winpp::detail::InternalBackBufferHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalBackBufferHandle>(backBuffer, winpp::HandleKind::back_buffer);
    if (!p) return winpp::error(6u, "gdi::flush");
    p->m_bb.flush(x, y);
    return result<void>();
}

// ---------------------------------------------------------------
// ObjectSelector（Handle 版）
// ---------------------------------------------------------------
inline ObjectSelector::ObjectSelector(const handle& dc, const handle& obj) noexcept
    : m_hdc(nullptr), m_old(nullptr) {
    std::shared_ptr<winpp::detail::InternalDcHandle> pDc =
        winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(dc, winpp::HandleKind::device_context);
    if (!pDc) return;

    HGDIOBJ raw = nullptr;
    if (obj.kind == winpp::HandleKind::pen) {
        std::shared_ptr<winpp::detail::InternalPenHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalPenHandle>(obj, winpp::HandleKind::pen);
        if (p) raw = reinterpret_cast<HGDIOBJ>(p->m_pen.get());
    } else if (obj.kind == winpp::HandleKind::brush) {
        std::shared_ptr<winpp::detail::InternalBrushHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalBrushHandle>(obj, winpp::HandleKind::brush);
        if (p) raw = reinterpret_cast<HGDIOBJ>(p->m_brush.get());
    } else if (obj.kind == winpp::HandleKind::font) {
        std::shared_ptr<winpp::detail::InternalFontHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalFontHandle>(obj, winpp::HandleKind::font);
        if (p) raw = reinterpret_cast<HGDIOBJ>(p->m_font.get());
    }
    if (raw == nullptr) return;

    m_hdc = pDc->m_ctx.GetNative();
    if (m_hdc != nullptr) m_old = ::SelectObject(m_hdc, raw);
}

inline ObjectSelector::~ObjectSelector() {
    if (m_hdc != nullptr && m_old != nullptr) ::SelectObject(m_hdc, m_old);
}

#undef WINPP_GDI_DC_GUARD

}  // namespace gdi
}  // namespace winpp
