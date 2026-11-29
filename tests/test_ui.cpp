#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

namespace {

winpp::ui::WindowOptions make_opts() {
    winpp::ui::WindowOptions o;
    o.title = "WinAPI++ 测试窗口";
    o.width = 320;
    o.height = 240;
    o.style = WS_OVERLAPPEDWINDOW;
    o.center = false;
    return o;
}

void pump_messages() {
    MSG msg;
    while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
}

}  // namespace

WINPP_TEST_CASE("窗口：创建与销毁") {
    auto w = winpp::ui::Window::Create(make_opts());
    WINPP_CHECK(static_cast<bool>(w));
    if (!w) return;
    WINPP_CHECK(w.Value().IsValid());
    WINPP_CHECK(w.Value().GetNative() != nullptr);
}

WINPP_TEST_CASE("窗口：设置标题") {
    auto w = winpp::ui::Window::Create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }
    w.Value().SetTitle("新标题");

    wchar_t buf[64];
    ::ZeroMemory(buf, sizeof(buf));
    ::GetWindowTextW(w.Value().GetNative(), buf, 64);
    WINPP_CHECK(std::wstring(buf) == L"新标题");
}

WINPP_TEST_CASE("窗口：WM_CLOSE 处理器被调用") {
    auto w = winpp::ui::Window::Create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    int called = 0;
    w.Value().On(WM_CLOSE, [&called](winpp::ui::Window&, UINT, WPARAM, LPARAM) -> LRESULT {
        ++called;
        return 0;
    });

    ::PostMessageW(w.Value().GetNative(), WM_CLOSE, 0, 0);
    pump_messages();

    WINPP_CHECK_EQ(called, 1);
}

WINPP_TEST_CASE("窗口：Off 后处理器不再触发") {
    auto w = winpp::ui::Window::Create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    int called = 0;
    w.Value().On(WM_CLOSE, [&called](winpp::ui::Window&, UINT, WPARAM, LPARAM) -> LRESULT {
        ++called;
        return 0;
    });
    w.Value().Off(WM_CLOSE);

    ::PostMessageW(w.Value().GetNative(), WM_CLOSE, 0, 0);
    pump_messages();

    WINPP_CHECK_EQ(called, 0);
}

WINPP_TEST_CASE("控件：按钮创建与文本") {
    auto w = winpp::ui::Window::Create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    auto b = winpp::ui::Button::Create(w.Value().GetNative(), "点我", 1001, 10, 10, 120, 32);
    WINPP_CHECK(static_cast<bool>(b));
    if (!b) return;

    WINPP_CHECK(b.Value().IsValid());
    WINPP_CHECK_EQ(b.Value().GetText(), std::string("点我"));

    b.Value().SetText("改过了");
    WINPP_CHECK_EQ(b.Value().GetText(), std::string("改过了"));
}

WINPP_TEST_CASE("控件：编辑框文本") {
    auto w = winpp::ui::Window::Create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    auto e = winpp::ui::Edit::Create(w.Value().GetNative(), "初始内容", 1002, 10, 60, 200, 28);
    WINPP_CHECK(static_cast<bool>(e));
    if (!e) return;

    WINPP_CHECK_EQ(e.Value().GetText(), std::string("初始内容"));
}

WINPP_TEST_CASE("控件：列表框增项与读取") {
    auto w = winpp::ui::Window::Create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    auto lb = winpp::ui::ListBox::Create(w.Value().GetNative(), 1003, 10, 10, 160, 120);
    WINPP_CHECK(static_cast<bool>(lb));
    if (!lb) return;

    lb.Value().AddItem("第一项");
    lb.Value().AddItem("第二项");

    WINPP_CHECK_EQ(lb.Value().GetCount(), 2);
    WINPP_CHECK_EQ(lb.Value().GetItem(0), std::string("第一项"));
    WINPP_CHECK_EQ(lb.Value().GetItem(1), std::string("第二项"));
}

WINPP_TEST_CASE("DPI：窗口 DPI 可读取") {
    auto w = winpp::ui::Window::Create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }
    const unsigned int dpi = winpp::ui::GetWindowDpi(w.Value().GetNative());
    WINPP_CHECK(dpi >= 96u);
}
