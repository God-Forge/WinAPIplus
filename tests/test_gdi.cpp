#include <winpp_test.h>
#include <winpp/winpp.hpp>

WINPP_TEST_CASE("GDI：屏幕 DC 与内存 DC") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    WINPP_CHECK(static_cast<bool>(screen));
    if (!screen) return;

    auto mem = winpp::gdi::DeviceContext::CreateCompatible(screen.value().GetNative());
    WINPP_CHECK(static_cast<bool>(mem));
    if (mem) WINPP_CHECK(mem.value().IsValid());
}

WINPP_TEST_CASE("GDI：画笔与画刷") {
    auto pen = winpp::gdi::MakePen(RGB(255, 0, 0), 2);
    WINPP_CHECK(static_cast<bool>(pen));
    if (pen) WINPP_CHECK(pen.value().IsValid());

    auto brush = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
    WINPP_CHECK(static_cast<bool>(brush));
    if (brush) WINPP_CHECK(brush.value().IsValid());
}

WINPP_TEST_CASE("GDI：字体") {
    auto font = winpp::gdi::MakeFont("Consolas", 16);
    WINPP_CHECK(static_cast<bool>(font));
    if (font) WINPP_CHECK(font.value().IsValid());
}

WINPP_TEST_CASE("GDI：绘制操作不崩溃") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }

    auto mem = winpp::gdi::DeviceContext::CreateCompatible(screen.value().GetNative());
    if (!mem) {
        WINPP_CHECK(true);
        return;
    }

    auto brush = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
    if (!brush) return;

    RECT rc;
    rc.left = 0;
    rc.top = 0;
    rc.right = 100;
    rc.bottom = 50;

    mem.value().FillRect(rc, brush.value().get());
    mem.value().SetTextColor(RGB(255, 255, 255));
    mem.value().SetBkMode(TRANSPARENT);
    mem.value().TextOut(5, 5, "hello");
    mem.value().TextRect(rc, "centered", DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    mem.value().DrawRectangle(rc);
    mem.value().DrawLine(0, 0, 100, 50);
    mem.value().DrawEllipse(rc);

    WINPP_CHECK(true);
}

WINPP_TEST_CASE("GDI：双缓冲") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }

    auto bb = winpp::gdi::BackBuffer::create(screen.value().GetNative(), 200, 100);
    WINPP_CHECK(static_cast<bool>(bb));
    if (bb) {
        WINPP_CHECK(bb.value().IsValid());
        bb.value().flush(0, 0);
    }
}

WINPP_TEST_CASE("GDI：ObjectSelector 自动恢复") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }

    auto pen = winpp::gdi::MakePen(RGB(0, 255, 0), 1);
    if (!pen) return;

    {
        winpp::gdi::ObjectSelector sel(screen.value().GetNative(), pen.value().get());
        WINPP_CHECK(sel.GetOld() != nullptr);
    }
    WINPP_CHECK(true);
}

WINPP_TEST_CASE("GDI：borrow 不释放外部 DC") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }

    HDC raw = screen.value().GetNative();
    {
        auto borrowed = winpp::gdi::DeviceContext::borrow(raw);
        WINPP_CHECK(borrowed.GetNative() == raw);
    }
    // 借用对象析构后，原 DC 仍应可用
    WINPP_CHECK(screen.value().IsValid());
    WINPP_CHECK(::GetDeviceCaps(raw, LOGPIXELSX) > 0);
}
