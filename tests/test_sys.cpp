#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

// ---------------------------------------------------------------
// 注册表
// ---------------------------------------------------------------
WINPP_TEST_CASE("注册表：读取已知键") {
    auto k = winpp::sys::Key::Open(HKEY_CURRENT_USER, "Software", KEY_READ);
    WINPP_CHECK(static_cast<bool>(k));
}

WINPP_TEST_CASE("注册表：写入、读取、删除（受限环境自动跳过）") {
    const char* subkey = "Software\\WinAPPTests\\UnitTest";

    auto k = winpp::sys::Key::Create(HKEY_CURRENT_USER, subkey, KEY_ALL_ACCESS);
    if (!k) {
        // 部分受限进程只能读注册表，写会被拒绝（ERROR_ACCESS_DENIED）
        WINPP_CHECK(true);
        return;
    }

    WINPP_CHECK(static_cast<bool>(k.Value().SetString("Name", "值")));

    auto Get = k.Value().GetString("Name");
    WINPP_CHECK(static_cast<bool>(Get));
    if (Get) WINPP_CHECK_EQ(Get.Value(), std::string("值"));

    WINPP_CHECK(static_cast<bool>(k.Value().SetDword("Count", 42)));
    auto gd = k.Value().GetDword("Count");
    WINPP_CHECK(static_cast<bool>(gd));
    if (gd) WINPP_CHECK_EQ(gd.Value(), 42u);

    k = winpp::sys::Key();

    auto parent = winpp::sys::Key::Open(HKEY_CURRENT_USER, "Software\\WinAPPTests", KEY_ALL_ACCESS);
    if (parent) {
        WINPP_CHECK(static_cast<bool>(parent.Value().RemoveTree("UnitTest")));
    }
}

WINPP_TEST_CASE("注册表：打开不存在的键返回错误") {
    auto k = winpp::sys::Key::Open(HKEY_CURRENT_USER, "Software\\WinAPPTests\\NoSuchKey_12345");
    WINPP_CHECK(!k);
}

// ---------------------------------------------------------------
// 环境变量
// ---------------------------------------------------------------
WINPP_TEST_CASE("环境变量：设置、读取、删除") {
    const char* name = "WINPP_TEST_VAR";

    WINPP_CHECK(static_cast<bool>(winpp::sys::SetEnv(name, "hello")));

    auto v = winpp::sys::GetEnv(name);
    WINPP_CHECK(static_cast<bool>(v));
    if (v) WINPP_CHECK_EQ(v.Value(), std::string("hello"));

    WINPP_CHECK(static_cast<bool>(winpp::sys::UnsetEnv(name)));

    auto gone = winpp::sys::GetEnv(name);
    WINPP_CHECK(!gone);
}

WINPP_TEST_CASE("环境变量：ExpandEnv 展开引用") {
    WINPP_CHECK(static_cast<bool>(winpp::sys::SetEnv("WINPP_EXPAND_BASE", "D:\\demo")));
    const std::string r = winpp::sys::ExpandEnv("%WINPP_EXPAND_BASE%\\File.txt");
    WINPP_CHECK_EQ(r, std::string("D:\\demo\\File.txt"));
    WINPP_CHECK(static_cast<bool>(winpp::sys::UnsetEnv("WINPP_EXPAND_BASE")));
}

// ---------------------------------------------------------------
// 时间
// ---------------------------------------------------------------
WINPP_TEST_CASE("时间：本地时间合理") {
    const winpp::sys::SystemTime t = winpp::sys::NowLocal();
    WINPP_CHECK(t.year >= 2000);
    WINPP_CHECK(t.month >= 1 && t.month <= 12);
    WINPP_CHECK(t.day >= 1 && t.day <= 31);

    const std::string s = winpp::sys::FormatTime(t);
    WINPP_CHECK_EQ(s.size(), 19u);
}

WINPP_TEST_CASE("时间：Unix 毫秒时间戳") {
    const unsigned long long ms = winpp::sys::NowUnixMillis();
    WINPP_CHECK(ms > 1700000000000ull);  // 2023 年之后
}

// ---------------------------------------------------------------
// 剪贴板（无桌面会话时自动跳过）
// ---------------------------------------------------------------
WINPP_TEST_CASE("剪贴板：写入后读回") {
    const std::string GetText = "WinAPI++ 剪贴板测试";

    auto set = winpp::ui::SetClipboardText(GetText);
    if (!set) {
        WINPP_CHECK(true);  // 无桌面会话，跳过
        return;
    }

    auto Get = winpp::ui::GetClipboardText();
    WINPP_CHECK(static_cast<bool>(Get));
    if (Get) WINPP_CHECK_EQ(Get.Value(), GetText);
}
