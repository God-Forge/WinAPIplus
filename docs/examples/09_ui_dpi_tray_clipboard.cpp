// 09 · ui：DPI / TrayIcon / 剪贴板（统一 Handle API）
//
// 默认只读取剪贴板；加 --set-clipboard 才临时写入示例文本并在读回后恢复原文本。
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/09_ui_dpi_tray_clipboard.cpp -o build/09_ui_dpi_tray_clipboard.exe -luser32 -lshell32 -lgdi32
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    ::SetConsoleOutputCP(CP_UTF8);

    winpp::ui::EnableDpiAwareness();
    std::printf("desktop DPI=%u\n", winpp::ui::GetWindowDpi(::GetDesktopWindow()));

    winpp::ui::WindowOptions opts;
    opts.title = "WinAPI++ 托盘宿主（隐藏）";
    opts.width = 200;
    opts.height = 100;
    auto wr = winpp::ui::window::create(opts);
    if (!wr) {
        std::printf("window create failed: %s\n", wr.error().message().c_str());
        return 1;
    }
    auto dpi = winpp::ui::GetWindowDpi(wr.value());
    if (dpi) std::printf("window DPI=%u\n", dpi.value());

    auto tray = winpp::ui::TrayIcon::create(wr.value(), 1001, "WinAPI++ 托盘示例");
    std::printf("tray IsAdded before add=%d\n", tray ? winpp::ui::IsTrayIconAdded(tray.value()) : 0);
    if (!tray) {
        std::printf("tray add failed: %s\n", tray.error().message().c_str());
    } else {
        std::printf("tray IsAdded after add=%d\n", winpp::ui::IsTrayIconAdded(tray.value()) ? 1 : 0);
        (void)winpp::ui::SetTrayTooltip(tray.value(), "WinAPI++ 提示更新");
        (void)winpp::ui::RemoveTrayIcon(tray.value());
        std::printf("tray IsAdded after remove=%d\n", winpp::ui::IsTrayIconAdded(tray.value()) ? 1 : 0);
    }

    bool doSet = (argc > 1 && std::string(argv[1]) == "--set-clipboard");
    if (!doSet) {
        auto text = winpp::ui::GetClipboardText();
        if (text) {
            std::printf("clipboard text=[%s]\n", text.value().c_str());
        } else {
            std::printf("clipboard has no text: %s\n", text.error().message().c_str());
        }
    } else {
        auto old = winpp::ui::GetClipboardText();
        auto set = winpp::ui::SetClipboardText("WinAPI++ clipboard example");
        if (!set) {
            std::printf("SetClipboardText failed: %s\n", set.error().message().c_str());
            return 1;
        }
        auto now = winpp::ui::GetClipboardText();
        if (now) std::printf("clipboard read back=[%s]\n", now.value().c_str());
        if (old) {
            auto restore = winpp::ui::SetClipboardText(old.value());
            std::printf("clipboard restore ok=%d\n", restore ? 1 : 0);
        }
    }
    return 0;
}
