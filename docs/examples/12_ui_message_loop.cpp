// 12 · ui：全局消息循环 MessageLoop()（统一 Handle API）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/12_ui_message_loop.cpp -o build/12_ui_message_loop.exe -luser32 -lgdi32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    ::SetConsoleOutputCP(CP_UTF8);

    winpp::ui::WindowOptions opts;
    opts.title = "WinAPI++ MessageLoop 示例（1.5 秒后关闭）";
    opts.width = 320;
    opts.height = 200;

    auto wr = winpp::ui::window::create(opts);
    if (!wr) {
        std::printf("window::create failed: %s\n", wr.error().message().c_str());
        return 1;
    }

    auto wh = winpp::ui::GetNative(wr.value());
    if (!wh) {
        std::printf("GetNative failed\n");
        return 1;
    }

    (void)winpp::ui::on(wr.value(), WM_TIMER, [](winpp::handle self, UINT, WPARAM, LPARAM) -> LRESULT {
        auto hwnd = winpp::ui::GetNative(self);
        if (hwnd) ::KillTimer(hwnd.value(), 1);
        (void)winpp::ui::close(self);
        return 0;
    });
    ::SetTimer(wh.value(), 1, 1500, nullptr);
    (void)winpp::ui::show(wr.value());

    int code = winpp::ui::MessageLoop();
    std::printf("MessageLoop returned %d\n", code);
    return code;
}
