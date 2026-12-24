// WinAPI++ GDI 对象（画笔 / 画刷 / 字体）
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/traits.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

namespace winpp {
namespace gdi {

typedef winpp::PenHandle   pen;
typedef winpp::BrushHandle brush;
typedef winpp::FontHandle  font;

// 工厂返回统一句柄：HandleKind::pen / brush / font。
WINPP_NODISCARD result<handle> MakePen(COLORREF color, int width = 1, int style = PS_SOLID);
WINPP_NODISCARD result<handle> MakeSolidBrush(COLORREF color);
WINPP_NODISCARD result<handle> MakeFont(StringView face, int height,
                                         int weight = FW_NORMAL);

// 取 GDI 对象原生句柄（pen / brush / font）
WINPP_NODISCARD result<HGDIOBJ> GetObject(const handle& h);

// 把 GDI 对象选进 DC，析构时自动恢复原对象。参数均为 Handle。
class ObjectSelector {
public:
    ObjectSelector(const handle& dc, const handle& obj) noexcept;
    ~ObjectSelector();

    ObjectSelector(const ObjectSelector&) = delete;
    ObjectSelector& operator=(const ObjectSelector&) = delete;

    HGDIOBJ GetOld() const noexcept { return m_old; }

private:
    HDC     m_hdc;
    HGDIOBJ m_old;
};

}  // namespace gdi
}  // namespace winpp
