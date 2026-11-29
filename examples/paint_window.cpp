// M7 示例：GDI 双缓冲绘制
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    winpp::ui::EnableDpiAwareness();

    winpp::ui::WindowOptions opts;
    opts.title = "WinAPI++ GDI 示例";
    opts.width = 640;
    opts.height = 480;

    auto w = winpp::ui::Window::Create(opts);
    if (!w) {
        std::printf("创建窗口失败：%s\n", w.Error().message().c_str());
        return 1;
    }

    w.Value().On(WM_CLOSE, [](winpp::ui::Window& self, UINT, WPARAM, LPARAM) -> LRESULT {
        ::DestroyWindow(self.GetNative());
        return 0;
    });

    w.Value().On(WM_PAINT, [](winpp::ui::Window& self, UINT, WPARAM, LPARAM) -> LRESULT {
        PAINTSTRUCT ps;
        const HDC hdc = ::BeginPaint(self.GetNative(), &ps);

        RECT rc;
        ::GetClientRect(self.GetNative(), &rc);
        const int width = rc.right - rc.left;
        const int height = rc.bottom - rc.top;

        auto bb = winpp::gdi::BackBuffer::Create(hdc, width, height);
        if (bb) {
            auto mem = winpp::gdi::DeviceContext::Borrow(bb.Value().GetNative());

            auto bg = winpp::gdi::MakeSolidBrush(RGB(32, 32, 32));
            auto accent = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
            auto Font = winpp::gdi::MakeFont("Segoe UI", 28);

            RECT full;
            full.left = 0;
            full.top = 0;
            full.right = width;
            full.bottom = height;
            if (bg) mem.FillRect(full, bg.Value().Get());

            RECT box;
            box.left = 40;
            box.top = 40;
            box.right = 240;
            box.bottom = 140;
            if (accent) mem.FillRect(box, accent.Value().Get());

            if (Font) {
                winpp::gdi::ObjectSelector sel(bb.Value().GetNative(), Font.Value().Get());
                mem.SetTextColor(RGB(240, 240, 240));
                mem.SetBkMode(TRANSPARENT);
                mem.TextOut(50, 170, "WinAPI++ GDI");
            }

            mem.SetTextColor(RGB(200, 200, 200));
            mem.TextOut(50, 220, "双缓冲绘制，不闪烁");

            mem.DrawRectangle(full);
            mem.DrawLine(0, 0, width, height);
            mem.DrawEllipse(box);

            bb.Value().Flush(0, 0);
        }

        ::EndPaint(self.GetNative(), &ps);
        return 0;
    });

    w.Value().Show();
    return w.Value().Run();
}
