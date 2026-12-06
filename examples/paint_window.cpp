// M7 示例：GDI 双缓冲绘制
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

    w.value().on(WM_CLOSE, [](winpp::ui::window& self, UINT, WPARAM, LPARAM) -> LRESULT {
        ::DestroyWindow(self.GetNative());
        return 0;
    });

    w.value().on(WM_PAINT, [](winpp::ui::window& self, UINT, WPARAM, LPARAM) -> LRESULT {
        PAINTSTRUCT ps;
        const HDC hdc = ::BeginPaint(self.GetNative(), &ps);

        RECT rc;
        ::GetClientRect(self.GetNative(), &rc);
        const int width = rc.right - rc.left;
        const int height = rc.bottom - rc.top;

        auto bb = winpp::gdi::BackBuffer::create(hdc, width, height);
        if (bb) {
            auto mem = winpp::gdi::DeviceContext::borrow(bb.value().GetNative());

            auto bg = winpp::gdi::MakeSolidBrush(RGB(32, 32, 32));
            auto accent = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
            auto font = winpp::gdi::MakeFont("Segoe UI", 28);

            RECT full;
            full.left = 0;
            full.top = 0;
            full.right = width;
            full.bottom = height;
            if (bg) mem.FillRect(full, bg.value().get());

            RECT box;
            box.left = 40;
            box.top = 40;
            box.right = 240;
            box.bottom = 140;
            if (accent) mem.FillRect(box, accent.value().get());

            if (font) {
                winpp::gdi::ObjectSelector sel(bb.value().GetNative(), font.value().get());
                mem.SetTextColor(RGB(240, 240, 240));
                mem.SetBkMode(TRANSPARENT);
                mem.TextOut(50, 170, "WinAPI++ GDI");
            }

            mem.SetTextColor(RGB(200, 200, 200));
            mem.TextOut(50, 220, "双缓冲绘制，不闪烁");

            mem.DrawRectangle(full);
            mem.DrawLine(0, 0, width, height);
            mem.DrawEllipse(box);

            bb.value().flush(0, 0);
        }

        ::EndPaint(self.GetNative(), &ps);
        return 0;
    });

    w.value().show();
    return w.value().run();
}
