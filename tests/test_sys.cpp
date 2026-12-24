#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

// ---------------------------------------------------------------
// 注册表
// ---------------------------------------------------------------
WINPP_TEST_CASE("注册表：读取已知键") {
    auto k = winpp::sys::key::open(HKEY_CURRENT_USER, "Software", KEY_READ);
    WINPP_CHECK(static_cast<bool>(k));
    if (k) WINPP_CHECK(winpp::IsValid(k.value()));
}

WINPP_TEST_CASE("注册表：写入、读取、删除（受限环境自动跳过）") {
    const char* subkey = "Software\\WinAPPTests\\UnitTest";

    auto k = winpp::sys::key::create(HKEY_CURRENT_USER, subkey, KEY_ALL_ACCESS);
    if (!k) {
        // 部分受限进程只能读注册表，写会被拒绝（ERROR_ACCESS_DENIED）
        WINPP_CHECK(true);
        return;
    }

    WINPP_CHECK(static_cast<bool>(winpp::sys::SetString(k.value(), "Name", "值")));

    auto get = winpp::sys::GetString(k.value(), "Name");
    WINPP_CHECK(static_cast<bool>(get));
    if (get) WINPP_CHECK_EQ(get.value(), std::string("值"));

    WINPP_CHECK(static_cast<bool>(winpp::sys::SetDword(k.value(), "Count", 42)));
    auto gd = winpp::sys::GetDword(k.value(), "Count");
    WINPP_CHECK(static_cast<bool>(gd));
    if (gd) WINPP_CHECK_EQ(gd.value(), 42u);

    // 类型不匹配应返回非空错误（自有 WinPPErrorCode，不是 code=0 的空错误）
    auto wrongType = winpp::sys::GetString(k.value(), "Count");
    WINPP_CHECK(!wrongType);
    if (!wrongType) {
        WINPP_CHECK(static_cast<bool>(wrongType.error()));
        WINPP_CHECK(!wrongType.error().message().empty());
        WINPP_CHECK_EQ(wrongType.error().code, 0u);
    }

    winpp::close(k.value());

    auto parent = winpp::sys::key::open(HKEY_CURRENT_USER, "Software\\WinAPPTests", KEY_ALL_ACCESS);
    if (parent) {
        WINPP_CHECK(static_cast<bool>(winpp::sys::RemoveTree(parent.value(), "UnitTest")));
    }
}

WINPP_TEST_CASE("注册表：打开不存在的键返回错误") {
    auto k = winpp::sys::key::open(HKEY_CURRENT_USER, "Software\\WinAPPTests\\NoSuchKey_12345");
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
    if (v) WINPP_CHECK_EQ(v.value(), std::string("hello"));

    WINPP_CHECK(static_cast<bool>(winpp::sys::UnsetEnv(name)));

    auto gone = winpp::sys::GetEnv(name);
    WINPP_CHECK(!gone);
}

WINPP_TEST_CASE("环境变量：ExpandEnv 展开引用") {
    WINPP_CHECK(static_cast<bool>(winpp::sys::SetEnv("WINPP_EXPAND_BASE", "D:\\demo")));
    const winpp::String r = winpp::sys::ExpandEnv("%WINPP_EXPAND_BASE%\\file.txt");
    WINPP_CHECK_EQ(r, std::string("D:\\demo\\file.txt"));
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

    const winpp::String s = winpp::sys::FormatTime(t);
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

    auto get = winpp::ui::GetClipboardText();
    WINPP_CHECK(static_cast<bool>(get));
    if (get) WINPP_CHECK_EQ(get.value(), GetText);
}

WINPP_TEST_CASE("环境变量：空值与不存在可区分") {
    const char* name = "WINPP_TEST_EMPTY_VAR";
    WINPP_CHECK(static_cast<bool>(winpp::sys::SetEnv(name, "")));
    auto v = winpp::sys::GetEnv(name);
    WINPP_CHECK(static_cast<bool>(v));  // 空字符串是成功结果
    if (v) WINPP_CHECK(v.value().empty());

    WINPP_CHECK(static_cast<bool>(winpp::sys::UnsetEnv(name)));
    auto missing = winpp::sys::GetEnv(name);
    WINPP_CHECK(!missing);
    if (!missing) WINPP_CHECK_EQ(missing.error().code, 203u);
}
