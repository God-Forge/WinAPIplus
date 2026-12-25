// 10 · gdi：DeviceContext / BackBuffer / pen / brush / font / ObjectSelector（统一 Handle API）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/10_图形绘制与双缓冲.cpp -o build/10_图形绘制与双缓冲.exe -luser32 -lgdi32
#include <winpp/winpp.hpp>

#include <cstdio>

static LRESULT onPaint(winpp::handle self, UINT, WPARAM, LPARAM) {
    auto native = winpp::ui::GetNative(self);
    if (!native) return 0;
    const HWND hwnd = native.value();

    PAINTSTRUCT ps;
    HDC hdc = ::BeginPaint(hwnd, &ps);

    {
        auto paintDc = winpp::gdi::DeviceContext::borrow(hdc);
        auto bb = winpp::gdi::BackBuffer::create(hdc, 420, 320);
        if (bb) {
            const RECT rc = {0, 0, 420, 320};

            auto bbHdc = winpp::gdi::GetDc(bb.value());
            if (bbHdc) {
                auto mem = winpp::gdi::DeviceContext::borrow(bbHdc.value());
                if (mem) {
                    auto bg = winpp::gdi::MakeSolidBrush(RGB(245, 248, 255));
                    if (bg) (void)winpp::gdi::FillRect(mem.value(), rc, bg.value());

                    auto pen = winpp::gdi::MakePen(RGB(220, 60, 60), 3);
                    if (pen) {
                        winpp::gdi::ObjectSelector sel(mem.value(), pen.value());
                        std::printf("ObjectSelector old pen=%p\n", static_cast<void*>(sel.GetOld()));
                        (void)winpp::gdi::DrawLine(mem.value(), 20, 20, 400, 20);
                        (void)winpp::gdi::DrawRectangle(mem.value(), rc);
                        RECT e = {60, 70, 160, 150};
                        (void)winpp::gdi::DrawEllipse(mem.value(), e);
                    }

                    auto font = winpp::gdi::MakeFont("Consolas", 22);
                    if (font) {
                        winpp::gdi::ObjectSelector sel(mem.value(), font.value());
                        (void)winpp::gdi::SetBkMode(mem.value(), TRANSPARENT);
                        (void)winpp::gdi::SetTextColor(mem.value(), RGB(20, 20, 20));
                        (void)winpp::gdi::TextOut(mem.value(), 20, 40, "Hello WinAPI++ GDI");
                        RECT textRc = {20, 170, 400, 300};
                        (void)winpp::gdi::SetTextColor(mem.value(), RGB(40, 80, 160));
                        (void)winpp::gdi::SetBkColor(mem.value(), RGB(245, 248, 255));
                        (void)winpp::gdi::TextRect(mem.value(), textRc,
                            "TextRect: DT_LEFT + DT_WORDBREAK 多行文字排版示例", DT_LEFT | DT_WORDBREAK);
                    }
                }
            }
            (void)winpp::gdi::flush(bb.value(), 0, 0);
        } else {
            std::printf("BackBuffer::create failed: %s\n", bb.error().message().c_str());
        }
    }

    ::EndPaint(hwnd, &ps);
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

    auto wh = winpp::ui::GetNative(wr.value());
    if (!wh) {
        std::printf("GetNative failed\n");
        return 1;
    }

    auto wdc = winpp::gdi::DeviceContext::FromWindow(wh.value());
    if (wdc) {
        auto whdc = winpp::gdi::GetDc(wdc.value());
        std::printf("window DC IsValid=%d GetNative=%p\n",
                    winpp::IsValid(wdc.value()) ? 1 : 0,
                    whdc ? static_cast<void*>(whdc.value()) : nullptr);
        if (whdc) {
            auto memDc = winpp::gdi::DeviceContext::CreateCompatible(whdc.value());
            if (memDc) {
                std::printf("memory DC IsValid=%d\n", winpp::IsValid(memDc.value()) ? 1 : 0);
                (void)winpp::close(memDc.value());
                std::printf("memory DC after release IsValid=%d\n", winpp::IsValid(memDc.value()) ? 1 : 0);
            }
        }
        winpp::close(wdc.value());
    }

    (void)winpp::ui::on(wr.value(), WM_PAINT, onPaint);
    (void)winpp::ui::on(wr.value(), WM_TIMER, [](winpp::handle self, UINT, WPARAM, LPARAM) -> LRESULT {
        auto hwnd = winpp::ui::GetNative(self);
        if (hwnd) ::KillTimer(hwnd.value(), 1);
        (void)winpp::ui::close(self);
        return 0;
    });
    ::SetTimer(wh.value(), 1, 1500, nullptr);

    (void)winpp::ui::show(wr.value());
    auto rr = winpp::ui::run(wr.value());
    return rr ? rr.value() : 1;
}
