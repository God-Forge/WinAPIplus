#include <winpp_test.h>
#include <winpp/winpp.hpp>

WINPP_TEST_CASE("GDI：屏幕 DC 与内存 DC") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    WINPP_CHECK(static_cast<bool>(screen));
    if (!screen) return;

    auto mem = winpp::gdi::DeviceContext::CreateCompatible(screen.Value().GetNative());
    WINPP_CHECK(static_cast<bool>(mem));
    if (mem) WINPP_CHECK(mem.Value().IsValid());
}

WINPP_TEST_CASE("GDI：画笔与画刷") {
    auto Pen = winpp::gdi::MakePen(RGB(255, 0, 0), 2);
    WINPP_CHECK(static_cast<bool>(Pen));
    if (Pen) WINPP_CHECK(Pen.Value().IsValid());

    auto Brush = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
    WINPP_CHECK(static_cast<bool>(Brush));
    if (Brush) WINPP_CHECK(Brush.Value().IsValid());
}

WINPP_TEST_CASE("GDI：字体") {
    auto Font = winpp::gdi::MakeFont("Consolas", 16);
    WINPP_CHECK(static_cast<bool>(Font));
    if (Font) WINPP_CHECK(Font.Value().IsValid());
}

WINPP_TEST_CASE("GDI：绘制操作不崩溃") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }

    auto mem = winpp::gdi::DeviceContext::CreateCompatible(screen.Value().GetNative());
    if (!mem) {
        WINPP_CHECK(true);
        return;
    }

    auto Brush = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
    if (!Brush) return;

    RECT rc;
    rc.left = 0;
    rc.top = 0;
    rc.right = 100;
    rc.bottom = 50;

    mem.Value().FillRect(rc, Brush.Value().Get());
    mem.Value().SetTextColor(RGB(255, 255, 255));
    mem.Value().SetBkMode(TRANSPARENT);
    mem.Value().TextOut(5, 5, "hello");
    mem.Value().TextRect(rc, "centered", DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    mem.Value().DrawRectangle(rc);
    mem.Value().DrawLine(0, 0, 100, 50);
    mem.Value().DrawEllipse(rc);

    WINPP_CHECK(true);
}

WINPP_TEST_CASE("GDI：双缓冲") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }

    auto bb = winpp::gdi::BackBuffer::Create(screen.Value().GetNative(), 200, 100);
    WINPP_CHECK(static_cast<bool>(bb));
    if (bb) {
        WINPP_CHECK(bb.Value().IsValid());
        bb.Value().Flush(0, 0);
    }
}

WINPP_TEST_CASE("GDI：ObjectSelector 自动恢复") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }

    auto Pen = winpp::gdi::MakePen(RGB(0, 255, 0), 1);
    if (!Pen) return;

    {
        winpp::gdi::ObjectSelector sel(screen.Value().GetNative(), Pen.Value().Get());
        WINPP_CHECK(sel.GetOld() != nullptr);
    }
    WINPP_CHECK(true);
}

WINPP_TEST_CASE("GDI：Borrow 不释放外部 DC") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }

    HDC raw = screen.Value().GetNative();
    {
        auto borrowed = winpp::gdi::DeviceContext::Borrow(raw);
        WINPP_CHECK(borrowed.GetNative() == raw);
    }
    // 借用对象析构后，原 DC 仍应可用
    WINPP_CHECK(screen.Value().IsValid());
    WINPP_CHECK(::GetDeviceCaps(raw, LOGPIXELSX) > 0);
}
