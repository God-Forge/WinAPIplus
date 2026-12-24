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
// 内部保存 DC 与 GDI 对象的 handle 副本，保证 selector 存活期间两者不会被释放。
class ObjectSelector {
public:
    ObjectSelector(const handle& dc, const handle& obj) noexcept;
    ~ObjectSelector();

    ObjectSelector(const ObjectSelector&) = delete;
    ObjectSelector& operator=(const ObjectSelector&) = delete;

    HGDIOBJ GetOld() const noexcept { return m_old; }

private:
    winpp::handle m_dc;    // 保活 DC
    winpp::handle m_obj;   // 保活被选中的 GDI 对象
    HDC     m_hdc;
    HGDIOBJ m_old;
};

}  // namespace gdi
}  // namespace winpp
