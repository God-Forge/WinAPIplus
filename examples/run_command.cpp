// M3 示例：执行命令并捕获输出
#include <winpp/winpp.hpp>

#include <cstdio>

int main(int argc, char** argv) {
    winpp::sys::ProcessOptions opts;
    opts.command_line = (argc > 1) ? winpp::StringView(argv[1]) : winpp::StringView("cmd /c echo hello from WinAPI++");
    opts.capture_stdout = true;
    opts.capture_stderr = true;

    auto r = winpp::sys::Run(opts);
    if (!r) {
        std::printf("执行失败：%s\n", r.Error().message().c_str());
        return 1;
    }

    std::printf("退出码: %lu\n", r.Value().exit_code);
    std::printf("stdout: %s\n", r.Value().out.c_str());
    if (!r.Value().err.empty()) {
        std::printf("stderr: %s\n", r.Value().err.c_str());
    }
    return 0;
}
