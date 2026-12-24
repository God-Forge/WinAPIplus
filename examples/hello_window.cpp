// M4 示例：最小窗口 + 控件（统一 Handle API）
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    winpp::ui::EnableDpiAwareness();

    winpp::ui::WindowOptions opts;
    opts.title = "WinAPI++ 示例窗口";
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

    auto btn = winpp::ui::button::create(w.value(), "按钮", 1001, 20, 20, 120, 32);
    auto ed = winpp::ui::edit::create(w.value(), "输入点什么", 1002, 20, 70, 200, 28);

    (void)btn;
    (void)ed;

    (void)winpp::ui::show(w.value());
    auto r = winpp::ui::run(w.value());
    return r ? r.value() : 1;
}
