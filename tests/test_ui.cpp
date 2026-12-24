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
    auto w = winpp::ui::window::create(make_opts());
    WINPP_CHECK(static_cast<bool>(w));
    if (!w) return;
    WINPP_CHECK(winpp::IsValid(w.value()));
    WINPP_CHECK(w.value().kind == winpp::HandleKind::window);
    auto hwnd = winpp::ui::GetNative(w.value());
    WINPP_CHECK(static_cast<bool>(hwnd));
    if (hwnd) WINPP_CHECK(hwnd.value() != nullptr);
}

WINPP_TEST_CASE("窗口：设置标题") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }
    WINPP_CHECK(static_cast<bool>(winpp::ui::SetTitle(w.value(), "新标题")));

    auto hwnd = winpp::ui::GetNative(w.value());
    WINPP_CHECK(static_cast<bool>(hwnd));
    if (hwnd) {
        wchar_t buf[64];
        ::ZeroMemory(buf, sizeof(buf));
        ::GetWindowTextW(hwnd.value(), buf, 64);
        WINPP_CHECK(std::wstring(buf) == L"新标题");
    }
}

WINPP_TEST_CASE("窗口：WM_CLOSE 处理器被调用") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    int called = 0;
    auto hr = winpp::ui::on(w.value(), WM_CLOSE, [&called](winpp::handle, UINT, WPARAM, LPARAM) -> LRESULT {
        ++called;
        return 0;
    });
    WINPP_CHECK(static_cast<bool>(hr));

    auto hwnd = winpp::ui::GetNative(w.value());
    WINPP_CHECK(static_cast<bool>(hwnd));
    if (hwnd) ::PostMessageW(hwnd.value(), WM_CLOSE, 0, 0);
    pump_messages();

    WINPP_CHECK_EQ(called, 1);
}

WINPP_TEST_CASE("窗口：off 后处理器不再触发") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    int called = 0;
    auto hr = winpp::ui::on(w.value(), WM_CLOSE, [&called](winpp::handle, UINT, WPARAM, LPARAM) -> LRESULT {
        ++called;
        return 0;
    });
    WINPP_CHECK(static_cast<bool>(hr));
    WINPP_CHECK(static_cast<bool>(winpp::ui::off(w.value(), WM_CLOSE)));

    auto hwnd = winpp::ui::GetNative(w.value());
    WINPP_CHECK(static_cast<bool>(hwnd));
    if (hwnd) ::PostMessageW(hwnd.value(), WM_CLOSE, 0, 0);
    pump_messages();

    WINPP_CHECK_EQ(called, 0);
}

WINPP_TEST_CASE("控件：按钮创建与文本") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    auto b = winpp::ui::button::create(w.value(), "点我", 1001, 10, 10, 120, 32);
    WINPP_CHECK(static_cast<bool>(b));
    if (!b) return;

    WINPP_CHECK(winpp::IsValid(b.value()));
    WINPP_CHECK(b.value().kind == winpp::HandleKind::button);
    auto t1 = winpp::ui::GetText(b.value());
    WINPP_CHECK(static_cast<bool>(t1));
    if (t1) WINPP_CHECK_EQ(t1.value(), std::string("点我"));

    WINPP_CHECK(static_cast<bool>(winpp::ui::SetText(b.value(), "改过了")));
    auto t2 = winpp::ui::GetText(b.value());
    WINPP_CHECK(static_cast<bool>(t2));
    if (t2) WINPP_CHECK_EQ(t2.value(), std::string("改过了"));
}

WINPP_TEST_CASE("控件：编辑框文本") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    auto e = winpp::ui::edit::create(w.value(), "初始内容", 1002, 10, 60, 200, 28);
    WINPP_CHECK(static_cast<bool>(e));
    if (!e) return;

    auto t = winpp::ui::GetText(e.value());
    WINPP_CHECK(static_cast<bool>(t));
    if (t) WINPP_CHECK_EQ(t.value(), std::string("初始内容"));
}

WINPP_TEST_CASE("控件：列表框增项与读取") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }

    auto lb = winpp::ui::ListBox::create(w.value(), 1003, 10, 10, 160, 120);
    WINPP_CHECK(static_cast<bool>(lb));
    if (!lb) return;

    WINPP_CHECK(static_cast<bool>(winpp::ui::AddItem(lb.value(), "第一项")));
    WINPP_CHECK(static_cast<bool>(winpp::ui::AddItem(lb.value(), "第二项")));

    auto cnt = winpp::ui::GetCount(lb.value());
    WINPP_CHECK(static_cast<bool>(cnt));
    if (cnt) WINPP_CHECK_EQ(cnt.value(), 2);

    auto i0 = winpp::ui::GetItem(lb.value(), 0);
    auto i1 = winpp::ui::GetItem(lb.value(), 1);
    WINPP_CHECK(static_cast<bool>(i0));
    WINPP_CHECK(static_cast<bool>(i1));
    if (i0) WINPP_CHECK_EQ(i0.value(), std::string("第一项"));
    if (i1) WINPP_CHECK_EQ(i1.value(), std::string("第二项"));
}

WINPP_TEST_CASE("DPI：窗口 DPI 可读取") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }
    auto dpi = winpp::ui::GetWindowDpi(w.value());
    WINPP_CHECK(static_cast<bool>(dpi));
    if (dpi) WINPP_CHECK(dpi.value() >= 96u);
}

WINPP_TEST_CASE("窗口/控件：系统销毁后 Handle 失效") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }
    auto btn = winpp::ui::button::create(w.value(), "按钮", 2001, 10, 10, 80, 24);
    WINPP_CHECK(static_cast<bool>(btn));
    if (!btn) return;

    auto hwnd = winpp::ui::GetNative(w.value());
    WINPP_CHECK(static_cast<bool>(hwnd));
    if (hwnd) ::DestroyWindow(hwnd.value());
    pump_messages();

    WINPP_CHECK(!winpp::IsValid(w.value()));
    WINPP_CHECK(!winpp::IsValid(btn.value()));

    auto txt = winpp::ui::GetText(btn.value());
    WINPP_CHECK(!txt);
    if (!txt) WINPP_CHECK_EQ(txt.error().code, 6u);

    auto native = winpp::ui::GetNative(w.value());
    WINPP_CHECK(!native);
}

WINPP_TEST_CASE("窗口：回调内 on/off 重入安全") {
    auto w = winpp::ui::window::create(make_opts());
    if (!w) {
        WINPP_CHECK(false);
        return;
    }
    auto hwnd = winpp::ui::GetNative(w.value());
    if (!hwnd) {
        WINPP_CHECK(false);
        return;
    }

    int first = 0;
    int second = 0;
    auto r = winpp::ui::on(w.value(), WM_APP, [&](winpp::handle self, UINT, WPARAM, LPARAM) -> LRESULT {
        ++first;
        (void)winpp::ui::off(self, WM_APP);
        (void)winpp::ui::on(self, WM_APP, [&](winpp::handle, UINT, WPARAM, LPARAM) -> LRESULT {
            ++second;
            return 0;
        });
        return 0;
    });
    WINPP_CHECK(static_cast<bool>(r));

    ::PostMessageW(hwnd.value(), WM_APP, 0, 0);
    pump_messages();
    WINPP_CHECK_EQ(first, 1);
    WINPP_CHECK_EQ(second, 0);

    ::PostMessageW(hwnd.value(), WM_APP, 0, 0);
    pump_messages();
    WINPP_CHECK_EQ(first, 1);
    WINPP_CHECK_EQ(second, 1);
}
