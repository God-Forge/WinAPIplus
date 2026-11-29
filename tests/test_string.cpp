#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

WINPP_TEST_CASE("UTF-8 与 UTF-16 往返（中文）") {
    const std::string u8 = "你好，世界";
    const std::wstring w = winpp::ToWide(winpp::StringView(u8.data(), u8.size()));
    WINPP_CHECK(!w.empty());
    const std::string back = winpp::ToUtf8(winpp::WStringView(w.data(), w.size()));
    WINPP_CHECK_EQ(back, u8);
}

WINPP_TEST_CASE("StringView 垫片基础行为") {
    winpp::StringView sv("abc");
    WINPP_CHECK_EQ(sv.size(), 3u);
    WINPP_CHECK(sv == winpp::StringView("abc"));
    WINPP_CHECK(sv != winpp::StringView("abd"));
    WINPP_CHECK(sv.substr(1, 2) == winpp::StringView("bc"));
}

WINPP_TEST_CASE("StringView 从 std::string 构造") {
    const std::string s = "hello";
    winpp::StringView sv(s);
    WINPP_CHECK_EQ(sv.size(), 5u);
    WINPP_CHECK(sv == winpp::StringView("hello"));
}

WINPP_TEST_CASE("WideString 适配器") {
    winpp::WideString ws("测试");
    WINPP_CHECK(ws.c_str() != nullptr);
    WINPP_CHECK_EQ(ws.str().size(), 2u);
}
