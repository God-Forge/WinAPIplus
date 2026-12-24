// 10 · gdi：DeviceContext / BackBuffer / pen / brush / font / ObjectSelector
//
// 运行后会显示一个双缓冲绘制窗口约 1.5 秒后自动关闭。
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/10_gdi_draw.cpp -o build/10_gdi_draw.exe -luser32 -lgdi32
#include <winpp/winpp.hpp>

#include <cstdio>

static LRESULT onPaint(winpp::ui::window& self, UINT, WPARAM, LPARAM) {
    PAINTSTRUCT ps;
    HDC hdc = ::BeginPaint(self.GetNative(), &ps);

    {
        // 借用 BeginPaint 的 HDC（析构不释放）
        winpp::gdi::DeviceContext paintDc = winpp::gdi::DeviceContext::borrow(hdc);
        auto bb = winpp::gdi::BackBuffer::create(paintDc.GetNative(), 420, 320);
        if (bb) {
            const RECT rc = {0, 0, 420, 320};

            // 借用内存 DC 绘制
            winpp::gdi::DeviceContext mem = winpp::gdi::DeviceContext::borrow(bb.value().GetNative());

            auto bg = winpp::gdi::MakeSolidBrush(RGB(245, 248, 255));
            if (bg) mem.FillRect(rc, bg.value().get());

            auto pen = winpp::gdi::MakePen(RGB(220, 60, 60), 3);
            if (pen) {
                winpp::gdi::ObjectSelector sel(mem.GetNative(), pen.value().get());
                std::printf("ObjectSelector old pen=%p\n", static_cast<void*>(sel.GetOld()));
                mem.DrawLine(20, 20, 400, 20);
                mem.DrawRectangle(rc);
                mem.DrawEllipse(RECT{60, 70, 160, 150});
            }

            auto font = winpp::gdi::MakeFont("Consolas", 22);
            if (font) {
                winpp::gdi::ObjectSelector sel(mem.GetNative(), font.value().get());
                mem.SetBkMode(TRANSPARENT);
                mem.SetTextColor(RGB(20, 20, 20));
                mem.TextOut(20, 40, "Hello WinAPI++ GDI");
                RECT textRc = {20, 170, 400, 300};
                mem.SetTextColor(RGB(40, 80, 160));
                mem.SetBkColor(RGB(245, 248, 255));
                mem.TextRect(textRc, "TextRect: DT_LEFT + DT_WORDBREAK 多行文字排版示例", DT_LEFT | DT_WORDBREAK);
            }

            // 一次性贴回目标 DC
            bb.value().flush(0, 0);
        } else {
            std::printf("BackBuffer::create failed: %s\n", bb.error().message().c_str());
        }
    }

    ::EndPaint(self.GetNative(), &ps);
    return 0;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    ::SetConsoleOutputCP(CP_UTF8);

    winpp::ui::WindowOptions opts;
    opts.title = "WinAPI++ GDI 示例（1.5 秒后关闭）";
    opts.width = 420;
    opts.height = 320;

    auto wr = winpp::ui::window::create(opts);
    if (!wr) {
        std::printf("window create failed: %s\n", wr.error().message().c_str());
        return 1;
    }
    winpp::ui::window& w = wr.value();

    // ---- DeviceContext：FromWindow / CreateCompatible / release ----
    auto wdc = winpp::gdi::DeviceContext::FromWindow(w.GetNative());
    if (wdc) {
        std::printf("window DC IsValid=%d GetNative=%p\n",
                    wdc.value().IsValid() ? 1 : 0,
                    static_cast<void*>(wdc.value().GetNative()));
        auto memDc = winpp::gdi::DeviceContext::CreateCompatible(wdc.value().GetNative());
        if (memDc) {
            std::printf("memory DC IsValid=%d\n", memDc.value().IsValid() ? 1 : 0);
            memDc.value().release();
            std::printf("memory DC after release IsValid=%d\n", memDc.value().IsValid() ? 1 : 0);
        }
        wdc.value().release();
    }

    // ---- 重绘处理器 + 自动关闭 ----
    w.on(WM_PAINT, onPaint);
    w.on(WM_TIMER, [](winpp::ui::window& self, UINT, WPARAM, LPARAM) -> LRESULT {
        ::KillTimer(self.GetNative(), 1);
        self.close();
        return 0;
    });
    ::SetTimer(w.GetNative(), 1, 1500, nullptr);

    w.show();
    return w.run();
}
