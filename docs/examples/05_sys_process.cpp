// 05 · sys：run / process（同步执行、捕获输出、异步启动、等待与终止）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/05_sys_process.cpp -o build/05_sys_process.exe
#include <winpp/winpp.hpp>

#include <cstdio>

static void printResult(const winpp::result<winpp::sys::ProcessResult>& r) {
    if (!r) {
        std::printf("run failed: %s\n", r.error().message().c_str());
        return;
    }
    const winpp::sys::ProcessResult& res = r.value();
    std::printf("exit_code=%lu out=[%s] err=[%s]\n",
                res.exit_code, res.out.c_str(), res.err.c_str());
}

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    // ---- sys::run：同步执行 + 捕获 stdout ----
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo hello";
    opts.working_dir = "";              // 空 = 继承当前目录
    opts.capture_stdout = true;
    opts.capture_stderr = false;
    printResult(winpp::sys::run(opts));

    // ---- sys::run：捕获 stderr ----
    opts = winpp::sys::ProcessOptions();
    opts.command_line = "cmd /c echo oops 1>&2";
    opts.capture_stdout = false;
    opts.capture_stderr = true;
    printResult(winpp::sys::run(opts));

    // ---- sys::run：退出码 ----
    opts = winpp::sys::ProcessOptions();
    opts.command_line = "cmd /c exit 3";
    printResult(winpp::sys::run(opts));

    // ---- process::spawn：异步启动后 wait() ----
    winpp::sys::ProcessOptions spawnOpts;
    spawnOpts.command_line = "cmd /c exit 7";
    auto p = winpp::sys::process::spawn(spawnOpts);
    if (!p) {
        std::printf("spawn failed: %s\n", p.error().message().c_str());
        return 1;
    }
    std::printf("spawned: IsValid=%d GetNative=%p\n",
                p.value().IsValid() ? 1 : 0,
                static_cast<void*>(p.value().GetNative()));
    auto code = p.value().wait();
    if (code) std::printf("wait exit code=%lu\n", code.value());
    // Spawn 不捕获输出（capture_* 只对 run() 生效），这里两个字符串为空
    std::printf("captured stdout=[%s] stderr=[%s]\n",
                p.value().GetCapturedStdout().c_str(),
                p.value().GetCapturedStderr().c_str());

    // ---- process::kill：终止长任务进程 ----
    winpp::sys::ProcessOptions longOpts;
    longOpts.command_line = "cmd /c ping -n 30 127.0.0.1 >nul";
    auto q = winpp::sys::process::spawn(longOpts);
    if (!q) {
        std::printf("spawn(long) failed: %s\n", q.error().message().c_str());
        return 1;
    }
    q.value().kill(42);                // 强制终止，退出码 42
    auto killed = q.value().wait();
    if (killed) std::printf("killed process exit code=%lu\n", killed.value());
    return 0;
}
