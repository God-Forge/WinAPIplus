#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

WINPP_TEST_CASE("进程：捕获 stdout") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo hello";
    opts.capture_stdout = true;

    auto r = winpp::sys::run(opts);
    WINPP_CHECK(static_cast<bool>(r));
    if (r) {
        WINPP_CHECK(r.value().out.find("hello") != std::string::npos);
        WINPP_CHECK_EQ(r.value().exit_code, 0u);
    }
}

WINPP_TEST_CASE("进程：退出码传递") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c exit 3";

    auto r = winpp::sys::run(opts);
    WINPP_CHECK(static_cast<bool>(r));
    if (r) WINPP_CHECK_EQ(r.value().exit_code, 3u);
}

WINPP_TEST_CASE("进程：捕获 stderr") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo oops 1>&2";
    opts.capture_stderr = true;

    auto r = winpp::sys::run(opts);
    WINPP_CHECK(static_cast<bool>(r));
    if (r) WINPP_CHECK(r.value().err.find("oops") != std::string::npos);
}

WINPP_TEST_CASE("进程：spawn 后 wait") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c exit 0";

    auto p = winpp::sys::process::spawn(opts);
    WINPP_CHECK(static_cast<bool>(p));
    if (p) {
        WINPP_CHECK(winpp::IsValid(p.value()));
        WINPP_CHECK(p.value().kind == winpp::HandleKind::process);
        auto code = winpp::sys::wait(p.value());
        WINPP_CHECK(static_cast<bool>(code));
        if (code) WINPP_CHECK_EQ(code.value(), 0u);
    }
}

WINPP_TEST_CASE("进程：不存在的命令返回错误") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "no_such_program_xyz_12345";

    auto r = winpp::sys::run(opts);
    WINPP_CHECK(!r);
}

WINPP_TEST_CASE("进程：仅捕获 stdout 时 stderr 不混入") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo onlyout & echo onlyerr 1>&2";
    opts.capture_stdout = true;

    auto r = winpp::sys::run(opts);
    WINPP_CHECK(static_cast<bool>(r));
    if (r) {
        WINPP_CHECK(r.value().out.find("onlyout") != winpp::String::npos);
        WINPP_CHECK(r.value().out.find("onlyerr") == winpp::String::npos);
    }
}

WINPP_TEST_CASE("进程：空命令行与超时返回错误") {
    winpp::sys::ProcessOptions empty;
    auto bad = winpp::sys::run(empty);
    WINPP_CHECK(!bad);
    if (!bad) WINPP_CHECK_EQ(bad.error().code, 87u);

    winpp::sys::ProcessOptions slow;
    slow.command_line = "cmd /c ping -n 20 127.0.0.1 >nul";
    slow.timeout_ms = 200;
    auto timed = winpp::sys::run(slow);
    WINPP_CHECK(!timed);
    if (!timed) WINPP_CHECK_EQ(timed.error().code, 1460u);
}
