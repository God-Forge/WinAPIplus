#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

WINPP_TEST_CASE("进程：捕获 stdout") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo hello";
    opts.capture_stdout = true;

    auto r = winpp::sys::Run(opts);
    WINPP_CHECK(static_cast<bool>(r));
    if (r) {
        WINPP_CHECK(r.Value().out.find("hello") != std::string::npos);
        WINPP_CHECK_EQ(r.Value().exit_code, 0u);
    }
}

WINPP_TEST_CASE("进程：退出码传递") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c exit 3";

    auto r = winpp::sys::Run(opts);
    WINPP_CHECK(static_cast<bool>(r));
    if (r) WINPP_CHECK_EQ(r.Value().exit_code, 3u);
}

WINPP_TEST_CASE("进程：捕获 stderr") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo oops 1>&2";
    opts.capture_stderr = true;

    auto r = winpp::sys::Run(opts);
    WINPP_CHECK(static_cast<bool>(r));
    if (r) WINPP_CHECK(r.Value().err.find("oops") != std::string::npos);
}

WINPP_TEST_CASE("进程：Spawn 后 Wait") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c exit 0";

    auto p = winpp::sys::Process::Spawn(opts);
    WINPP_CHECK(static_cast<bool>(p));
    if (p) {
        WINPP_CHECK(p.Value().IsValid());
        auto code = p.Value().Wait();
        WINPP_CHECK(static_cast<bool>(code));
        if (code) WINPP_CHECK_EQ(code.Value(), 0u);
    }
}

WINPP_TEST_CASE("进程：不存在的命令返回错误") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "no_such_program_xyz_12345";

    auto r = winpp::sys::Run(opts);
    WINPP_CHECK(!r);
}
