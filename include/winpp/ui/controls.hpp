// WinAPI++ 控件薄壳
//
// 只做创建、取文本、启停、显隐这类薄封装，不引入布局引擎。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <string>
#include <utility>

namespace winpp {
namespace ui {

class Control {
public:
    Control() noexcept : m_hWnd(nullptr) {}
    Control(Control&& other) noexcept;
    Control& operator=(Control&& other) noexcept;
    Control(const Control&) = delete;
    Control& operator=(const Control&) = delete;
    ~Control();

    bool IsValid() const noexcept;
    HWND GetNative() const noexcept { return m_hWnd; }

    void SetText(StringView GetText);
    std::string GetText() const;
    void SetEnabled(bool On);
    void Show(int cmd = SW_SHOW);
    void Hide() noexcept;

protected:
    void destroy() noexcept;
    HWND m_hWnd;
};

class Button : public Control {
public:
    static Result<Button> Create(HWND parent, StringView GetText, int id,
                                 int x, int y, int w, int h);
};

class Edit : public Control {
public:
    static Result<Edit> Create(HWND parent, StringView GetText, int id,
                               int x, int y, int w, int h);
};

class ListBox : public Control {
public:
    static Result<ListBox> Create(HWND parent, int id, int x, int y, int w, int h);

    void        AddItem(StringView GetText);
    int         GetCount() const;
    std::string GetItem(int index) const;
    int         GetSelection() const;
    void        SetSelection(int index);
};

}  // namespace ui
}  // namespace winpp

#include <winpp/detail/controls.inl>
