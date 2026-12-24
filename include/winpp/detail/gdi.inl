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

inline result<void> DeviceContext::FillRect(const RECT& rc, HBRUSH brush) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::FillRect");
    if (!::FillRect(m_hDc, &rc, brush)) return winpp::CaptureLastError("FillRect");
    return result<void>();
}

inline result<void> DeviceContext::TextOut(int x, int y, StringView text) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::TextOut");
    const winpp::WideString w(text);
    if (!::TextOutW(m_hDc, x, y, w.c_str(), static_cast<int>(w.str().size()))) {
        return winpp::CaptureLastError("TextOutW");
    }
    return result<void>();
}

inline result<void> DeviceContext::TextRect(const RECT& rc, StringView text, unsigned format) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::TextRect");
    const winpp::WideString w(text);
    RECT r = rc;
    const int n = ::DrawTextW(m_hDc, w.c_str(), static_cast<int>(w.str().size()), &r, format);
    if (n == 0 && !text.empty()) return winpp::CaptureLastError("DrawTextW");
    return result<void>();
}

inline result<void> DeviceContext::SetTextColor(COLORREF color) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::SetTextColor");
    if (::SetTextColor(m_hDc, color) == CLR_INVALID) {
        return winpp::CaptureLastError("SetTextColor");
    }
    return result<void>();
}

inline result<void> DeviceContext::SetBkMode(int mode) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::SetBkMode");
    if (::SetBkMode(m_hDc, mode) == 0) return winpp::CaptureLastError("SetBkMode");
    return result<void>();
}

inline result<void> DeviceContext::SetBkColor(COLORREF color) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::SetBkColor");
    if (::SetBkColor(m_hDc, color) == CLR_INVALID) {
        return winpp::CaptureLastError("SetBkColor");
    }
    return result<void>();
}

inline result<void> DeviceContext::DrawRectangle(const RECT& rc) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::DrawRectangle");
    if (!::Rectangle(m_hDc, rc.left, rc.top, rc.right, rc.bottom)) {
        return winpp::CaptureLastError("Rectangle");
    }
    return result<void>();
}

inline result<void> DeviceContext::DrawLine(int x1, int y1, int x2, int y2) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::DrawLine");
    if (!::MoveToEx(m_hDc, x1, y1, nullptr)) return winpp::CaptureLastError("MoveToEx");
    if (!::LineTo(m_hDc, x2, y2)) return winpp::CaptureLastError("LineTo");
    return result<void>();
}

inline result<void> DeviceContext::DrawEllipse(const RECT& rc) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::DrawEllipse");
    if (!::Ellipse(m_hDc, rc.left, rc.top, rc.right, rc.bottom)) {
        return winpp::CaptureLastError("Ellipse");
    }
    return result<void>();
}

// ---------------------------------------------------------------
// BackBuffer
// ---------------------------------------------------------------
inline BackBuffer::BackBuffer() noexcept
    : m_hMemDc(nullptr), m_hBitmap(nullptr), m_hOldBitmap(nullptr),
      m_hTarget(nullptr), m_nWidth(0), m_nHeight(0), m_targetDc() {}

inline BackBuffer::BackBuffer(BackBuffer&& other) noexcept
    : m_hMemDc(other.m_hMemDc), m_hBitmap(other.m_hBitmap), m_hOldBitmap(other.m_hOldBitmap),
      m_hTarget(other.m_hTarget), m_nWidth(other.m_nWidth), m_nHeight(other.m_nHeight),
      m_targetDc(std::move(other.m_targetDc)) {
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
        m_targetDc = std::move(other.m_targetDc);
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
    m_targetDc = winpp::handle();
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

    const HGDIOBJ oldObj = ::SelectObject(mem, bmp);
    if (oldObj == nullptr || oldObj == HGDI_ERROR) {
        const DWORD err = ::GetLastError();
        ::DeleteObject(bmp);
        ::DeleteDC(mem);
        if (err != 0) return winpp::error(static_cast<unsigned long>(err), "SelectObject");
        return winpp::CaptureLastError("SelectObject");
    }

    BackBuffer bb;
    bb.m_hMemDc = mem;
    bb.m_hBitmap = bmp;
    bb.m_hOldBitmap = oldObj;
    bb.m_hTarget = target;
    bb.m_nWidth = width;
    bb.m_nHeight = height;
    return winpp::detail::makeHandle<winpp::detail::InternalBackBufferHandle>(
        winpp::HandleKind::back_buffer, std::move(bb));
}

inline result<handle> BackBuffer::create(const handle& targetDc, int width, int height) {
    std::shared_ptr<winpp::detail::InternalDcHandle> pDc =
        winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(
            targetDc, winpp::HandleKind::device_context);
    if (!pDc) return winpp::error(6u, "BackBuffer::create");
    const HDC hdc = pDc->m_ctx.GetNative();
    if (hdc == nullptr) return winpp::error(6u, "BackBuffer::create");

    auto bh = create(hdc, width, height);
    if (!bh) return bh;

    std::shared_ptr<winpp::detail::InternalBackBufferHandle> pBb =
        winpp::detail::resolveHandle<winpp::detail::InternalBackBufferHandle>(
            bh.value(), winpp::HandleKind::back_buffer);
    if (pBb) pBb->m_bb.m_targetDc = targetDc;  // 保活目标 DC
    return bh;
}

inline result<void> BackBuffer::flush(int x, int y) {
    if (m_hMemDc == nullptr || m_hTarget == nullptr) {
        return winpp::error(6u, "BackBuffer::flush");
    }
    if (!::BitBlt(m_hTarget, x, y, m_nWidth, m_nHeight, m_hMemDc, 0, 0, SRCCOPY)) {
        return winpp::CaptureLastError("BitBlt");
    }
    return result<void>();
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
// Handle 绘制操作：把 Win32 返回值检查结果原样返回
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
    return pDc->m_ctx.FillRect(rc, pBrush->m_brush.get());
}

inline result<void> TextOut(const handle& dc, int x, int y, StringView text) {
    WINPP_GDI_DC_GUARD("gdi::TextOut");
    return pDc->m_ctx.TextOut(x, y, text);
}

inline result<void> TextRect(const handle& dc, const RECT& rc, StringView text, unsigned format) {
    WINPP_GDI_DC_GUARD("gdi::TextRect");
    return pDc->m_ctx.TextRect(rc, text, format);
}

inline result<void> SetTextColor(const handle& dc, COLORREF color) {
    WINPP_GDI_DC_GUARD("gdi::SetTextColor");
    return pDc->m_ctx.SetTextColor(color);
}

inline result<void> SetBkMode(const handle& dc, int mode) {
    WINPP_GDI_DC_GUARD("gdi::SetBkMode");
    return pDc->m_ctx.SetBkMode(mode);
}

inline result<void> SetBkColor(const handle& dc, COLORREF color) {
    WINPP_GDI_DC_GUARD("gdi::SetBkColor");
    return pDc->m_ctx.SetBkColor(color);
}

inline result<void> DrawRectangle(const handle& dc, const RECT& rc) {
    WINPP_GDI_DC_GUARD("gdi::DrawRectangle");
    return pDc->m_ctx.DrawRectangle(rc);
}

inline result<void> DrawLine(const handle& dc, int x1, int y1, int x2, int y2) {
    WINPP_GDI_DC_GUARD("gdi::DrawLine");
    return pDc->m_ctx.DrawLine(x1, y1, x2, y2);
}

inline result<void> DrawEllipse(const handle& dc, const RECT& rc) {
    WINPP_GDI_DC_GUARD("gdi::DrawEllipse");
    return pDc->m_ctx.DrawEllipse(rc);
}

inline result<void> flush(const handle& backBuffer, int x, int y) {
    std::shared_ptr<winpp::detail::InternalBackBufferHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalBackBufferHandle>(backBuffer, winpp::HandleKind::back_buffer);
    if (!p) return winpp::error(6u, "gdi::flush");
    return p->m_bb.flush(x, y);
}

// ---------------------------------------------------------------
// ObjectSelector（Handle 版）：保存 dc/obj handle 保活
// ---------------------------------------------------------------
inline ObjectSelector::ObjectSelector(const handle& dc, const handle& obj) noexcept
    : m_dc(dc), m_obj(obj), m_hdc(nullptr), m_old(nullptr) {
    std::shared_ptr<winpp::detail::InternalDcHandle> pDc =
        winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(dc, winpp::HandleKind::device_context);
    if (!pDc) {
        m_dc = winpp::handle();
        m_obj = winpp::handle();
        return;
    }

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
    if (raw == nullptr) {
        m_dc = winpp::handle();
        m_obj = winpp::handle();
        return;
    }

    m_hdc = pDc->m_ctx.GetNative();
    if (m_hdc == nullptr) {
        m_dc = winpp::handle();
        m_obj = winpp::handle();
        return;
    }

    const HGDIOBJ old = ::SelectObject(m_hdc, raw);
    if (old == nullptr || old == HGDI_ERROR) {
        m_hdc = nullptr;
        m_dc = winpp::handle();
        m_obj = winpp::handle();
        return;
    }
    m_old = old;
}

inline ObjectSelector::~ObjectSelector() {
    // m_dc / m_obj 的 handle 成员在析构函数体之后才释放，此时 DC 与对象仍存活。
    if (m_hdc != nullptr && m_old != nullptr) ::SelectObject(m_hdc, m_old);
}

#undef WINPP_GDI_DC_GUARD

}  // namespace gdi
}  // namespace winpp
