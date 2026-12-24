#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

WINPP_TEST_CASE("UTF-8 与 UTF-16 往返（中文）") {
    const std::string u8 = "你好，世界";
    const std::wstring w = winpp::ToWide(winpp::StringView(u8.data(), u8.size()));
    WINPP_CHECK(!w.empty());
    const winpp::String back = winpp::ToUtf8(winpp::WStringView(w.data(), w.size()));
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

WINPP_TEST_CASE("String：SSO、堆增长与拷贝移动") {
    winpp::String empty;
    WINPP_CHECK(empty.empty());
    WINPP_CHECK_EQ(empty.size(), 0u);
    WINPP_CHECK(empty.c_str() != nullptr);
    WINPP_CHECK_EQ(empty.c_str()[0], '\0');

    winpp::String s("hello");
    WINPP_CHECK(!s.empty());
    WINPP_CHECK_EQ(s.size(), 5u);
    WINPP_CHECK_EQ(s, std::string("hello"));
    WINPP_CHECK_EQ(winpp::String::npos, static_cast<winpp::String::size_type>(-1));

    // 超过 SSO 容量 -> 堆分配并自动增长
    winpp::String longStr("0123456789abcdefghij");
    WINPP_CHECK_EQ(longStr.size(), 20u);
    WINPP_CHECK_EQ(longStr, "0123456789abcdefghij");
    longStr += "klmnopqrstuvwxyz";
    WINPP_CHECK_EQ(longStr.size(), 36u);
    WINPP_CHECK_EQ(longStr.substr(0, 10), "0123456789");
    WINPP_CHECK_EQ(longStr.substr(30), "uvwxyz");

    // 拷贝独立
    winpp::String copy(longStr);
    WINPP_CHECK_EQ(copy, longStr);
    copy += "!";
    WINPP_CHECK_EQ(copy.size(), 37u);
    WINPP_CHECK_EQ(longStr.size(), 36u);

    // 拷贝赋值：长 -> 短、短 -> 长
    winpp::String assignTarget("x");
    assignTarget = longStr;
    WINPP_CHECK_EQ(assignTarget, longStr);
    assignTarget = "short";
    WINPP_CHECK_EQ(assignTarget, "short");

    // 移动：O(1) 窃取堆缓冲，源对象回到空状态
    winpp::String moved(std::move(longStr));
    WINPP_CHECK_EQ(moved, "0123456789abcdefghijklmnopqrstuvwxyz");
    WINPP_CHECK(longStr.empty());
    WINPP_CHECK(longStr.c_str() != nullptr);

    winpp::String moveAssign("old");
    moveAssign = std::move(moved);
    WINPP_CHECK_EQ(moveAssign, "0123456789abcdefghijklmnopqrstuvwxyz");
    WINPP_CHECK(moved.empty());

    // SSO 之间的移动
    winpp::String smallSrc("abc");
    winpp::String smallDst(std::move(smallSrc));
    WINPP_CHECK_EQ(smallDst, "abc");
    WINPP_CHECK(smallSrc.empty());
}

WINPP_TEST_CASE("String：append 自引用、reserve、shrink、clear") {
    winpp::String s("abc");
    s += s;                     // 自追加（SSO -> 堆扩容）
    WINPP_CHECK_EQ(s, "abcabc");
    s.append(s.view());         // 追加自身视图
    WINPP_CHECK_EQ(s, "abcabcabcabc");
    s.append('!');
    s += "XYZ";
    s += std::string("123");
    WINPP_CHECK_EQ(s, "abcabcabcabc!XYZ123");

    winpp::String r;
    r.reserve(64);
    WINPP_CHECK(r.capacity() >= 64u);
    WINPP_CHECK(r.empty());
    r.append("abcdefghijklmnop", 16);
    WINPP_CHECK_EQ(r.size(), 16u);
    r.reserve(100);
    WINPP_CHECK(r.capacity() >= 100u);
    WINPP_CHECK_EQ(r, "abcdefghijklmnop");

    r.shrink_to_fit();
    WINPP_CHECK_EQ(r, "abcdefghijklmnop");
    r.clear();
    WINPP_CHECK(r.empty());
    WINPP_CHECK_EQ(r.c_str()[0], '\0');

    winpp::String tiny("0123456789abcdefghij");
    tiny.shrink_to_fit();
    WINPP_CHECK_EQ(tiny, "0123456789abcdefghij");
    tiny = "ab";
    tiny.shrink_to_fit();
    WINPP_CHECK_EQ(tiny, "ab");
}

WINPP_TEST_CASE("String：UTF-8 码点数与合法性") {
    winpp::String zh("你好，WinAPI++");
    WINPP_CHECK_EQ(zh.size(), 17u);
    WINPP_CHECK_EQ(zh.CodePointCount(), 11u);
    WINPP_CHECK(zh.IsValidUtf8());

    winpp::String emoji("\xF0\x9F\x98\x80", 4);
    WINPP_CHECK_EQ(emoji.size(), 4u);
    WINPP_CHECK_EQ(emoji.CodePointCount(), 1u);
    WINPP_CHECK(emoji.IsValidUtf8());

    winpp::String bad("\xFF", 1);
    WINPP_CHECK(!bad.IsValidUtf8());
    winpp::String cont("\x80", 1);
    WINPP_CHECK(!cont.IsValidUtf8());
    winpp::String overlong("\xC0\xAF", 2);
    WINPP_CHECK(!overlong.IsValidUtf8());
    winpp::String truncated("\xE4\xBD", 2);  // "你" 缺最后一字节
    WINPP_CHECK(!truncated.IsValidUtf8());
    WINPP_CHECK(!winpp::String("OK").IsValidUtf8() == false);
}

WINPP_TEST_CASE("String：查找、截取、比较与转换") {
    winpp::String s("你好，WinAPI++");
    WINPP_CHECK(s.find("WinAPI") != winpp::String::npos);
    WINPP_CHECK_EQ(s.find("WinAPI"), 9u);
    WINPP_CHECK_EQ(s.find('W'), 9u);
    WINPP_CHECK_EQ(s.find("不存在"), winpp::String::npos);
    WINPP_CHECK_EQ(s.substr(0, 6), "你好");

    winpp::String a("abc");
    winpp::String b("abd");
    WINPP_CHECK(a.compare(b) < 0);
    WINPP_CHECK(b.compare(a) > 0);
    WINPP_CHECK_EQ(a.compare("abc"), 0);

    WINPP_CHECK(a == std::string("abc"));
    WINPP_CHECK(std::string("abc") == a);
    WINPP_CHECK(a == "abc");
    WINPP_CHECK("abc" == a);
    WINPP_CHECK(a == winpp::StringView("abc"));
    WINPP_CHECK(winpp::StringView("abc") == a);
    WINPP_CHECK(a != std::string("abd"));
    WINPP_CHECK(a != b);

    std::string expected = a.to_string();
    WINPP_CHECK_EQ(expected, std::string("abc"));
    std::string source("from std");
    winpp::String fromStd(source);
    WINPP_CHECK_EQ(fromStd, source);
    winpp::String fromStd2 = winpp::String(std::string("moved in"));
    WINPP_CHECK_EQ(fromStd2, "moved in");

    winpp::StringView sv = a;
    WINPP_CHECK_EQ(sv.size(), 3u);
    WINPP_CHECK(sv == winpp::StringView("abc"));

    // String <-> WideString 往返
    winpp::String zh("中文测试");
    winpp::WideString ws(zh);
    winpp::String back = winpp::ToUtf8(winpp::WStringView(ws.str().data(), ws.str().size()));
    WINPP_CHECK_EQ(back, zh);
}
