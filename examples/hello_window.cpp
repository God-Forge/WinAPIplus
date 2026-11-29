// M4 示例：最小窗口 + 控件
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    winpp::ui::EnableDpiAwareness();

    winpp::ui::WindowOptions opts;
    opts.title = "WinAPI++ 示例窗口";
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

    auto btn = winpp::ui::Button::Create(w.Value().GetNative(), "按钮", 1001, 20, 20, 120, 32);
    auto ed = winpp::ui::Edit::Create(w.Value().GetNative(), "输入点什么", 1002, 20, 70, 200, 28);

    (void)btn;
    (void)ed;

    w.Value().Show();
    return w.Value().Run();
}
