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

    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo hello";
    opts.working_dir = "";
    opts.capture_stdout = true;
    opts.capture_stderr = false;
    printResult(winpp::sys::run(opts));

    opts = winpp::sys::ProcessOptions();
    opts.command_line = "cmd /c echo oops 1>&2";
    opts.capture_stdout = false;
    opts.capture_stderr = true;
    printResult(winpp::sys::run(opts));

    opts = winpp::sys::ProcessOptions();
    opts.command_line = "cmd /c exit 3";
    printResult(winpp::sys::run(opts));

    winpp::sys::ProcessOptions spawnOpts;
    spawnOpts.command_line = "cmd /c exit 7";
    auto p = winpp::sys::process::spawn(spawnOpts);
    if (!p) {
        std::printf("spawn failed: %s\n", p.error().message().c_str());
        return 1;
    }
    auto ph = winpp::sys::GetNative(p.value());
    std::printf("spawned: IsValid=%d GetNative=%p\n",
                winpp::IsValid(p.value()) ? 1 : 0,
                ph ? static_cast<void*>(ph.value()) : nullptr);
    auto code = winpp::sys::wait(p.value());
    if (code) std::printf("wait exit code=%lu\n", code.value());

    auto coutRes = winpp::sys::GetCapturedStdout(p.value());
    auto cerrRes = winpp::sys::GetCapturedStderr(p.value());
    std::printf("captured stdout=[%s] stderr=[%s]\n",
                coutRes ? coutRes.value().c_str() : "",
                cerrRes ? cerrRes.value().c_str() : "");

    winpp::sys::ProcessOptions longOpts;
    longOpts.command_line = "cmd /c ping -n 30 127.0.0.1 >nul";
    auto q = winpp::sys::process::spawn(longOpts);
    if (!q) {
        std::printf("spawn(long) failed: %s\n", q.error().message().c_str());
        return 1;
    }
    auto kr = winpp::sys::kill(q.value(), 42);
    std::printf("kill ok=%d\n", kr ? 1 : 0);
    auto killed = winpp::sys::wait(q.value());
    if (killed) std::printf("killed process exit code=%lu\n", killed.value());
    return 0;
}
