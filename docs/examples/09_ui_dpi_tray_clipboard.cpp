// 09 · ui：DPI / TrayIcon / 剪贴板
//
// 默认只读取剪贴板；加 --set-clipboard 才会临时写入示例文本，并在读回后恢复原文本。
// 托盘图标会添加后立刻移除，不会长期驻留。
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/09_ui_dpi_tray_clipboard.cpp -o build/09_ui_dpi_tray_clipboard.exe -luser32 -lshell32 -lgdi32
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    ::SetConsoleOutputCP(CP_UTF8);

    // ---- DPI ----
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
    std::printf("window DPI=%u\n", winpp::ui::GetWindowDpi(wr.value().GetNative()));

    // ---- TrayIcon ----
    winpp::ui::TrayIcon tray;
    std::printf("tray IsAdded before add=%d\n", tray.IsAdded() ? 1 : 0);
    auto add = tray.add(wr.value().GetNative(), 1001, "WinAPI++ 托盘示例");
    if (!add) {
        std::printf("tray add failed: %s\n", add.error().message().c_str());
    } else {
        std::printf("tray IsAdded after add=%d\n", tray.IsAdded() ? 1 : 0);
        tray.SetTooltip("WinAPI++ 提示更新");
        tray.remove();
        std::printf("tray IsAdded after remove=%d\n", tray.IsAdded() ? 1 : 0);
    }

    // ---- 剪贴板 ----
    bool doSet = (argc > 1 && std::string(argv[1]) == "--set-clipboard");
    if (!doSet) {
        auto text = winpp::ui::GetClipboardText();
        if (text) {
            std::printf("clipboard text=[%s]\n", text.value().c_str());
        } else {
            std::printf("clipboard has no text: %s\n", text.error().message().c_str());
        }
    } else {
        // 先备份旧文本，写入示例文本，读回验证，再恢复旧文本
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
