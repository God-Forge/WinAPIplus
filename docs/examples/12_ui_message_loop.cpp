// 12 · ui：全局消息循环 MessageLoop()
//
// 运行后会显示一个窗口约 1.5 秒后自动关闭，消息循环返回 WM_QUIT 的 wParam（0）。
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
    winpp::ui::window& w = wr.value();

    w.on(WM_TIMER, [](winpp::ui::window& self, UINT, WPARAM, LPARAM) -> LRESULT {
        ::KillTimer(self.GetNative(), 1);
        self.close();
        return 0;
    });
    ::SetTimer(w.GetNative(), 1, 1500, nullptr);
    w.show();

    // 全局消息循环：不需要绑定某个窗口；收到 WM_QUIT 时返回 msg.wParam
    int code = winpp::ui::MessageLoop();
    std::printf("MessageLoop returned %d\n", code);
    return code;
}
