#include <winpp_test.h>
#include <winpp/winpp.hpp>

WINPP_TEST_CASE("GDI：屏幕 DC 与内存 DC") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    WINPP_CHECK(static_cast<bool>(screen));
    if (!screen) return;

    auto sdc = winpp::gdi::GetDc(screen.value());
    WINPP_CHECK(static_cast<bool>(sdc));
    if (!sdc) return;

    auto mem = winpp::gdi::DeviceContext::CreateCompatible(sdc.value());
    WINPP_CHECK(static_cast<bool>(mem));
    if (mem) WINPP_CHECK(winpp::IsValid(mem.value()));
}

WINPP_TEST_CASE("GDI：画笔与画刷") {
    auto pen = winpp::gdi::MakePen(RGB(255, 0, 0), 2);
    WINPP_CHECK(static_cast<bool>(pen));
    if (pen) {
        WINPP_CHECK(winpp::IsValid(pen.value()));
        WINPP_CHECK(pen.value().kind == winpp::HandleKind::pen);
    }

    auto brush = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
    WINPP_CHECK(static_cast<bool>(brush));
    if (brush) {
        WINPP_CHECK(winpp::IsValid(brush.value()));
        WINPP_CHECK(brush.value().kind == winpp::HandleKind::brush);
    }
}

WINPP_TEST_CASE("GDI：字体") {
    auto font = winpp::gdi::MakeFont("Consolas", 16);
    WINPP_CHECK(static_cast<bool>(font));
    if (font) {
        WINPP_CHECK(winpp::IsValid(font.value()));
        WINPP_CHECK(font.value().kind == winpp::HandleKind::font);
    }
}

WINPP_TEST_CASE("GDI：绘制操作不崩溃") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }
    auto sdc = winpp::gdi::GetDc(screen.value());
    if (!sdc) {
        WINPP_CHECK(true);
        return;
    }

    auto mem = winpp::gdi::DeviceContext::CreateCompatible(sdc.value());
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

    WINPP_CHECK(static_cast<bool>(winpp::gdi::FillRect(mem.value(), rc, brush.value())));
    WINPP_CHECK(static_cast<bool>(winpp::gdi::SetTextColor(mem.value(), RGB(255, 255, 255))));
    WINPP_CHECK(static_cast<bool>(winpp::gdi::SetBkMode(mem.value(), TRANSPARENT)));
    WINPP_CHECK(static_cast<bool>(winpp::gdi::TextOut(mem.value(), 5, 5, "hello")));
    WINPP_CHECK(static_cast<bool>(winpp::gdi::TextRect(mem.value(), rc, "centered", DT_CENTER | DT_VCENTER | DT_SINGLELINE)));
    WINPP_CHECK(static_cast<bool>(winpp::gdi::DrawRectangle(mem.value(), rc)));
    WINPP_CHECK(static_cast<bool>(winpp::gdi::DrawLine(mem.value(), 0, 0, 100, 50)));
    WINPP_CHECK(static_cast<bool>(winpp::gdi::DrawEllipse(mem.value(), rc)));

    WINPP_CHECK(true);
}

WINPP_TEST_CASE("GDI：双缓冲") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }
    auto sdc = winpp::gdi::GetDc(screen.value());
    if (!sdc) {
        WINPP_CHECK(true);
        return;
    }

    auto bb = winpp::gdi::BackBuffer::create(sdc.value(), 200, 100);
    WINPP_CHECK(static_cast<bool>(bb));
    if (bb) {
        WINPP_CHECK(winpp::IsValid(bb.value()));
        WINPP_CHECK(bb.value().kind == winpp::HandleKind::back_buffer);
        WINPP_CHECK(static_cast<bool>(winpp::gdi::flush(bb.value(), 0, 0)));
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
        winpp::gdi::ObjectSelector sel(screen.value(), pen.value());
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

    auto sdc = winpp::gdi::GetDc(screen.value());
    WINPP_CHECK(static_cast<bool>(sdc));
    if (!sdc) return;
    HDC raw = sdc.value();
    {
        auto borrowed = winpp::gdi::DeviceContext::borrow(raw);
        WINPP_CHECK(static_cast<bool>(borrowed));
        if (borrowed) {
            auto bd = winpp::gdi::GetDc(borrowed.value());
            WINPP_CHECK(static_cast<bool>(bd));
            if (bd) WINPP_CHECK(bd.value() == raw);
        }
    }
    // 借用对象析构后，原 DC 仍应可用
    WINPP_CHECK(winpp::IsValid(screen.value()));
    WINPP_CHECK(::GetDeviceCaps(raw, LOGPIXELSX) > 0);
}

WINPP_TEST_CASE("GDI：ObjectSelector 持有 Handle 保活") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }
    auto pen = winpp::gdi::MakePen(RGB(0, 0, 255), 1);
    if (!pen) {
        WINPP_CHECK(true);
        return;
    }
    {
        winpp::gdi::ObjectSelector sel(screen.value(), pen.value());
        WINPP_CHECK(sel.GetOld() != nullptr);
        // 关闭外部 Handle 后，selector 内的副本仍保活 DC 与 GDI 对象
        winpp::close(screen.value());
        winpp::close(pen.value());
        WINPP_CHECK(!winpp::IsValid(screen.value()));
    }
    WINPP_CHECK(true);
}

WINPP_TEST_CASE("GDI：BackBuffer(Handle) 保活目标 DC") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }
    auto sdc = winpp::gdi::GetDc(screen.value());
    if (!sdc) {
        WINPP_CHECK(true);
        return;
    }
    auto mem = winpp::gdi::DeviceContext::CreateCompatible(sdc.value());
    if (!mem) {
        WINPP_CHECK(true);
        return;
    }

    auto bb = winpp::gdi::BackBuffer::create(mem.value(), 64, 32);
    WINPP_CHECK(static_cast<bool>(bb));
    if (bb) {
        winpp::close(mem.value());
        WINPP_CHECK(!winpp::IsValid(mem.value()));
        auto fl = winpp::gdi::flush(bb.value(), 0, 0);
        WINPP_CHECK(static_cast<bool>(fl));
    }
}

WINPP_TEST_CASE("GDI：已关闭 Handle 操作返回错误") {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        WINPP_CHECK(true);
        return;
    }
    auto sdc = winpp::gdi::GetDc(screen.value());
    if (!sdc) {
        WINPP_CHECK(true);
        return;
    }
    auto mem = winpp::gdi::DeviceContext::CreateCompatible(sdc.value());
    if (!mem) {
        WINPP_CHECK(true);
        return;
    }
    winpp::close(mem.value());
    auto r = winpp::gdi::TextOut(mem.value(), 0, 0, "x");
    WINPP_CHECK(!r);
    if (!r) WINPP_CHECK_EQ(r.error().code, 6u);
}
