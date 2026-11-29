#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

WINPP_TEST_CASE("文件：写入再读回（UTF-8 中文）") {
    const std::string path = "test_fs_roundtrip.txt";

    {
        auto f = winpp::fs::Open(path, winpp::fs::access::Write);
        WINPP_CHECK(static_cast<bool>(f));
        if (f) {
            auto w = f.Value().Write("你好，WinAPI++");
            WINPP_CHECK(static_cast<bool>(w));
        }
    }

    {
        auto f = winpp::fs::Open(path, winpp::fs::access::Read);
        WINPP_CHECK(static_cast<bool>(f));
        if (f) {
            auto GetText = f.Value().ReadText();
            WINPP_CHECK(static_cast<bool>(GetText));
            if (GetText) WINPP_CHECK_EQ(GetText.Value(), std::string("你好，WinAPI++"));

            auto sz = f.Value().GetSize();
            WINPP_CHECK(static_cast<bool>(sz));
            if (sz) WINPP_CHECK(sz.Value() > 0);
        }
    }

    WINPP_CHECK(winpp::fs::Exists(path));
    WINPP_CHECK(static_cast<bool>(winpp::fs::Remove(path)));
    WINPP_CHECK(!winpp::fs::Exists(path));
}

WINPP_TEST_CASE("文件：打开不存在的文件返回错误") {
    auto f = winpp::fs::Open("definitely_not_here_12345.txt", winpp::fs::access::Read);
    WINPP_CHECK(!f);
    if (!f) WINPP_CHECK(winpp::IsNotFound(f.Error()));
}

WINPP_TEST_CASE("路径：Join 拼接规则") {
    WINPP_CHECK_EQ(winpp::fs::Join("C:\\a", "b"), std::string("C:\\a\\b"));
    WINPP_CHECK_EQ(winpp::fs::Join("C:\\a\\", "b"), std::string("C:\\a\\b"));
    WINPP_CHECK_EQ(winpp::fs::Join("C:\\a", "D:\\b"), std::string("D:\\b"));
    WINPP_CHECK_EQ(winpp::fs::Join("", "b"), std::string("b"));
    WINPP_CHECK_EQ(winpp::fs::Join("C:\\a", ""), std::string("C:\\a"));
}

WINPP_TEST_CASE("路径：GetFullPath 展开为绝对路径") {
    auto p = winpp::fs::GetFullPath(".");
    WINPP_CHECK(static_cast<bool>(p));
    if (p) WINPP_CHECK(!p.Value().empty());
}

WINPP_TEST_CASE("路径：GetKnownFolder 返回非空") {
    // CSIDL_APPDATA = 0x001a
    auto p = winpp::fs::GetKnownFolder(0x001a);
    WINPP_CHECK(static_cast<bool>(p));
    if (p) WINPP_CHECK(!p.Value().empty());
}
