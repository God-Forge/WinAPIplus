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

class control {
public:
    control() noexcept : m_hWnd(nullptr) {}
    control(control&& other) noexcept;
    control& operator=(control&& other) noexcept;
    control(const control&) = delete;
    control& operator=(const control&) = delete;
    ~control();

    bool IsValid() const noexcept;
    HWND GetNative() const noexcept { return m_hWnd; }

    void SetText(StringView GetText);
    std::string GetText() const;
    void SetEnabled(bool on);
    void show(int cmd = SW_SHOW);
    void hide() noexcept;

protected:
    void destroy() noexcept;
    HWND m_hWnd;
};

class button : public control {
public:
    static result<button> create(HWND parent, StringView GetText, int id,
                                 int x, int y, int w, int h);
};

class edit : public control {
public:
    static result<edit> create(HWND parent, StringView GetText, int id,
                               int x, int y, int w, int h);
};

class ListBox : public control {
public:
    static result<ListBox> create(HWND parent, int id, int x, int y, int w, int h);

    void        AddItem(StringView GetText);
    int         GetCount() const;
    std::string GetItem(int index) const;
    int         GetSelection() const;
    void        SetSelection(int index);
};

}  // namespace ui
}  // namespace winpp

#include <winpp/detail/controls.inl>
