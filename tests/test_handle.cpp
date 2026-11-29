#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>
#include <utility>

WINPP_TEST_CASE("句柄默认无效") {
    winpp::FileHandle h;
    WINPP_CHECK(!h.IsValid());
    WINPP_CHECK(!h);
    WINPP_CHECK(h.Get() == INVALID_HANDLE_VALUE);
}

WINPP_TEST_CASE("句柄移动后源失效") {
    winpp::FileHandle a;
    winpp::FileHandle b(std::move(a));
    WINPP_CHECK(!b.IsValid());
    WINPP_CHECK(!a.IsValid());
}

WINPP_TEST_CASE("Error::message() 能格式化 Win32 错误码") {
    const winpp::Error e(2, "test");
    const std::string msg = e.message();
    WINPP_CHECK(!msg.empty());
}

WINPP_TEST_CASE("CaptureLastError() 捕获错误码") {
    ::SetLastError(1234);
    const winpp::Error e = winpp::CaptureLastError("test");
    WINPP_CHECK_EQ(e.Code, 1234u);
}

WINPP_TEST_CASE("Error 布尔语义") {
    winpp::Error none;
    WINPP_CHECK(!static_cast<bool>(none));

    winpp::Error bad(5);
    WINPP_CHECK(static_cast<bool>(bad));
    WINPP_CHECK(winpp::IsAccessDenied(bad));
}
