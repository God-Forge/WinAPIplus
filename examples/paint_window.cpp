// M7 示例：GDI 双缓冲绘制（统一 Handle API）
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    winpp::ui::EnableDpiAwareness();

    winpp::ui::WindowOptions opts;
    opts.title = "WinAPI++ GDI 示例";
    opts.width = 640;
    opts.height = 480;

    auto w = winpp::ui::window::create(opts);
    if (!w) {
        std::printf("创建窗口失败：%s\n", w.error().message().c_str());
        return 1;
    }

    (void)winpp::ui::on(w.value(), WM_CLOSE, [](winpp::handle self, UINT, WPARAM, LPARAM) -> LRESULT {
        auto hwnd = winpp::ui::GetNative(self);
        if (hwnd) ::DestroyWindow(hwnd.value());
        return 0;
    });

    (void)winpp::ui::on(w.value(), WM_PAINT, [](winpp::handle self, UINT, WPARAM, LPARAM) -> LRESULT {
        auto native = winpp::ui::GetNative(self);
        if (!native) return 0;
        const HWND hwnd = native.value();

        PAINTSTRUCT ps;
        const HDC hdc = ::BeginPaint(hwnd, &ps);

        RECT rc;
        ::GetClientRect(hwnd, &rc);
        const int width = rc.right - rc.left;
        const int height = rc.bottom - rc.top;

        auto bb = winpp::gdi::BackBuffer::create(hdc, width, height);
        if (bb) {
            auto bbDc = winpp::gdi::GetDc(bb.value());
            if (bbDc) {
                auto mem = winpp::gdi::DeviceContext::borrow(bbDc.value());
                if (mem) {
                    auto bg = winpp::gdi::MakeSolidBrush(RGB(32, 32, 32));
                    auto accent = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
                    auto font = winpp::gdi::MakeFont("Segoe UI", 28);

                    RECT full;
                    full.left = 0;
                    full.top = 0;
                    full.right = width;
                    full.bottom = height;
                    if (bg) (void)winpp::gdi::FillRect(mem.value(), full, bg.value());

                    RECT box;
                    box.left = 40;
                    box.top = 40;
                    box.right = 240;
                    box.bottom = 140;
                    if (accent) (void)winpp::gdi::FillRect(mem.value(), box, accent.value());

                    if (font) {
                        winpp::gdi::ObjectSelector sel(mem.value(), font.value());
                        (void)winpp::gdi::SetTextColor(mem.value(), RGB(240, 240, 240));
                        (void)winpp::gdi::SetBkMode(mem.value(), TRANSPARENT);
                        (void)winpp::gdi::TextOut(mem.value(), 50, 170, "WinAPI++ GDI");
                    }

                    (void)winpp::gdi::SetTextColor(mem.value(), RGB(200, 200, 200));
                    (void)winpp::gdi::TextOut(mem.value(), 50, 220, "双缓冲绘制，不闪烁");

                    (void)winpp::gdi::DrawRectangle(mem.value(), full);
                    (void)winpp::gdi::DrawLine(mem.value(), 0, 0, width, height);
                    (void)winpp::gdi::DrawEllipse(mem.value(), box);
                }
            }
            (void)winpp::gdi::flush(bb.value(), 0, 0);
        }

        ::EndPaint(hwnd, &ps);
        return 0;
    });

    (void)winpp::ui::show(w.value());
    auto r = winpp::ui::run(w.value());
    return r ? r.value() : 1;
}
