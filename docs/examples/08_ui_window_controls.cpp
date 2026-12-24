// 08 · ui：window / MessageLoop / button / edit / ListBox / ShowMessageBox
//
// 统一 Handle API：window::create / button::create 等返回 result<handle>，
// 操作由 ui 命名空间自由函数完成。
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/08_ui_window_controls.cpp -o build/08_ui_window_controls.exe -luser32 -lgdi32
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    ::SetConsoleOutputCP(CP_UTF8);

    winpp::ui::EnableDpiAwareness();

    winpp::ui::WindowOptions opts;
    opts.title = "WinAPI++ 窗口与控件示例";
    opts.width = 520;
    opts.height = 320;

    auto wr = winpp::ui::window::create(opts);
    if (!wr) {
        std::printf("window::create failed: %s\n", wr.error().message().c_str());
        return 1;
    }
    winpp::handle w = wr.value();
    auto wh = winpp::ui::GetNative(w);
    std::printf("window: IsValid=%d GetNative=%p\n",
                winpp::IsValid(w) ? 1 : 0,
                wh ? static_cast<void*>(wh.value()) : nullptr);

    if (argc > 1 && std::string(argv[1]) == "--messagebox" && wh) {
        int pressed = winpp::ui::ShowMessageBox(
            wh.value(), "这是 WinAPI++ 的消息框示例", "WinAPI++",
            MB_OK | MB_ICONINFORMATION);
        std::printf("ShowMessageBox returned %d\n", pressed);
    }

    auto btnR = winpp::ui::button::create(w, "点我", 101, 20, 20, 120, 32);
    auto edR = winpp::ui::edit::create(w, "初始文本", 102, 20, 70, 300, 28);
    auto lbR = winpp::ui::ListBox::create(w, 103, 20, 120, 300, 140);
    if (!btnR || !edR || !lbR) {
        std::printf("control create failed\n");
        return 1;
    }
    winpp::handle btn = btnR.value();
    winpp::handle ed = edR.value();
    winpp::handle lb = lbR.value();

    auto bh = winpp::ui::GetNative(btn);
    std::printf("button IsValid=%d GetNative=%p\n",
                winpp::IsValid(btn) ? 1 : 0,
                bh ? static_cast<void*>(bh.value()) : nullptr);
    (void)winpp::ui::SetText(btn, "已改名按钮");
    auto bt = winpp::ui::GetText(btn);
    if (bt) std::printf("button text=[%s]\n", bt.value().c_str());
    (void)winpp::ui::SetEnabled(btn, false);
    (void)winpp::ui::SetEnabled(btn, true);
    (void)winpp::ui::hide(btn);
    (void)winpp::ui::show(btn);

    (void)winpp::ui::SetText(ed, "编辑框的新文本");
    auto et = winpp::ui::GetText(ed);
    if (et) std::printf("edit text=[%s]\n", et.value().c_str());
    (void)winpp::ui::SetEnabled(ed, true);

    (void)winpp::ui::AddItem(lb, "第一项");
    (void)winpp::ui::AddItem(lb, "第二项");
    (void)winpp::ui::AddItem(lb, "第三项");
    auto cnt = winpp::ui::GetCount(lb);
    auto it1 = winpp::ui::GetItem(lb, 1);
    if (cnt && it1) std::printf("listbox count=%d item(1)=[%s]\n",
                                cnt.value(), it1.value().c_str());
    (void)winpp::ui::SetSelection(lb, 1);
    auto sel = winpp::ui::GetSelection(lb);
    if (sel) std::printf("listbox selection=%d\n", sel.value());

    (void)winpp::ui::on(w, WM_APP, [](winpp::handle, UINT, WPARAM, LPARAM) -> LRESULT { return 0; });
    (void)winpp::ui::off(w, WM_APP);

    (void)winpp::ui::on(w, WM_TIMER, [](winpp::handle self, UINT, WPARAM, LPARAM) -> LRESULT {
        auto hwnd = winpp::ui::GetNative(self);
        if (hwnd) ::KillTimer(hwnd.value(), 1);
        (void)winpp::ui::SetTitle(self, "定时器到，准备关闭");
        (void)winpp::ui::close(self);
        return 0;
    });
    if (wh) ::SetTimer(wh.value(), 1, 2000, nullptr);

    (void)winpp::ui::SetTitle(w, "WinAPI++ 窗口（2 秒后自动关闭）");
    (void)winpp::ui::hide(w);
    (void)winpp::ui::show(w);
    auto rr = winpp::ui::run(w);
    return rr ? rr.value() : 1;
}
