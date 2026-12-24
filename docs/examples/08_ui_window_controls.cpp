// 08 · ui：window / MessageLoop / button / edit / ListBox / ShowMessageBox
//
// 运行后会显示一个窗口约 2 秒后自动关闭（WM_TIMER -> close）。
// 加 --messagebox 参数会先弹出一个模态消息框（需要手动点掉）。
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/08_ui_window_controls.cpp -o build/08_ui_window_controls.exe -luser32 -lgdi32
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    ::SetConsoleOutputCP(CP_UTF8);

    // 进程级 DPI 感知：优先 Per-Monitor V2，老系统自动降级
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
    winpp::ui::window& w = wr.value();
    std::printf("window: IsValid=%d GetNative=%p\n",
                w.IsValid() ? 1 : 0, static_cast<void*>(w.GetNative()));

    // ---- 可选：模态消息框 ----
    if (argc > 1 && std::string(argv[1]) == "--messagebox") {
        int pressed = winpp::ui::ShowMessageBox(
            w.GetNative(), "这是 WinAPI++ 的消息框示例", "WinAPI++",
            MB_OK | MB_ICONINFORMATION);
        std::printf("ShowMessageBox returned %d\n", pressed);
    }

    // ---- 控件创建 ----
    auto btnR = winpp::ui::button::create(w.GetNative(), "点我", 101, 20, 20, 120, 32);
    auto edR = winpp::ui::edit::create(w.GetNative(), "初始文本", 102, 20, 70, 300, 28);
    auto lbR = winpp::ui::ListBox::create(w.GetNative(), 103, 20, 120, 300, 140);
    if (!btnR || !edR || !lbR) {
        std::printf("control create failed\n");
        return 1;
    }
    winpp::ui::button& btn = btnR.value();
    winpp::ui::edit& ed = edR.value();
    winpp::ui::ListBox& lb = lbR.value();

    // ---- control 公共方法：文本 / 启停 / 显隐 / 句柄 ----
    std::printf("button IsValid=%d GetNative=%p\n",
                btn.IsValid() ? 1 : 0, static_cast<void*>(btn.GetNative()));
    btn.SetText("已改名按钮");
    std::printf("button text=[%s]\n", btn.GetText().c_str());
    btn.SetEnabled(false);
    btn.SetEnabled(true);
    btn.hide();
    btn.show();

    ed.SetText("编辑框的新文本");
    std::printf("edit text=[%s]\n", ed.GetText().c_str());
    ed.SetEnabled(true);

    // ---- ListBox：添加、查询、选中 ----
    lb.AddItem("第一项");
    lb.AddItem("第二项");
    lb.AddItem("第三项");
    std::printf("listbox count=%d item(1)=[%s]\n",
                lb.GetCount(), lb.GetItem(1).c_str());
    lb.SetSelection(1);
    std::printf("listbox selection=%d\n", lb.GetSelection());

    // 注册/注销消息处理器：on() 之后再 off() 就会回到默认处理
    w.on(WM_APP, [](winpp::ui::window&, UINT, WPARAM, LPARAM) -> LRESULT { return 0; });
    w.off(WM_APP);

    // ---- 用定时器自动关闭窗口 ----
    w.on(WM_TIMER, [](winpp::ui::window& self, UINT, WPARAM, LPARAM) -> LRESULT {
        ::KillTimer(self.GetNative(), 1);
        self.SetTitle("定时器到，准备关闭");
        self.close();
        return 0;
    });
    ::SetTimer(w.GetNative(), 1, 2000, nullptr);

    w.SetTitle("WinAPI++ 窗口（2 秒后自动关闭）");
    w.hide();
    w.show();
    return w.run();
}
