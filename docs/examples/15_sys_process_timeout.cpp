// 15 · sys：进程输出分离、超时与异步 spawn/wait（第二份进程示例）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/15_sys_process_timeout.cpp -o build/15_sys_process_timeout.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo out & echo err 1>&2";
    opts.capture_stdout = true;
    auto onlyOut = winpp::sys::run(opts);
    if (onlyOut) {
        std::printf("stdout only: [%s] (stderr mixed in=%d)\n",
                    onlyOut.value().out.c_str(),
                    onlyOut.value().out.find("err") != winpp::String::npos ? 1 : 0);
    }

    winpp::sys::ProcessOptions slow;
    slow.command_line = "cmd /c ping -n 10 127.0.0.1 >nul";
    slow.timeout_ms = 200;
    auto timed = winpp::sys::run(slow);
    std::printf("timeout result=%d code=%lu\n",
                timed ? 1 : 0, timed ? 0ul : timed.error().code);

    winpp::sys::ProcessOptions empty;
    auto bad = winpp::sys::run(empty);
    std::printf("empty command result=%d code=%lu\n",
                bad ? 1 : 0, bad ? 0ul : bad.error().code);

    winpp::sys::ProcessOptions asyncOpts;
    asyncOpts.command_line = "cmd /c exit 5";
    auto p = winpp::sys::process::spawn(asyncOpts);
    if (p) {
        auto code = winpp::sys::wait(p.value());
        std::printf("spawn/wait exit=%lu\n", code ? code.value() : 0ul);
        winpp::close(p.value());
    }
    return 0;
}
